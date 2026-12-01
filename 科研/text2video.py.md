WanT2V.__init__() ── 加载 T5、DiT 和 VAE，配置设备与并行方式
        ↓
WanT2V.generate()
        ├─ 正向提示词、负向提示词 → T5 → 两份文本条件
        └─ 目标帧数、分辨率、种子 → 计算 latent 形状 → 随机噪声
        ↓
每个采样时间步：DiT 预测两次 → CFG 合并 → 采样器更新 latent
        ↓
最终 latent → 主进程用 VAE 解码 → 返回 [C, F, H, W]


这部分代码实现了Wan的文生视频推理流水线。Generate中调用的wan_t2v就是这里把提示词变成图像或者视频帧。

## init()：
它负责加载T5,VAE和DiT，设置它们的设备与并行方式。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261126212852.png)
这部分记录这条流水线在哪张卡上运行，以及后续采样要用哪些配置。
num_train_timesteps提供采样器所一句的训练时间步尺度，用户指定的推理迭代次数有generate()的sampling_steps单独传入。param_dtype则用于后续采样时的自动混合精度。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261126213024.png)
加载T5文本编码器，准备后续将提示词转换为文本特征的组件。
T5EncoderModel根据两个路径来加载编码器权重和分词器。
device指定构造时的设备，实际编码走CPU还是GPU有generate()根据self.t5_cpu选择。
shard_fn是预先绑定了当前device_id的分片函数。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261126213224.png)
加载VAE和DiT。准备负责latent采样预测的DiT，以及负责将最终latent解码为像素帧的VAE。
vae_stride用于后续计算输出帧数，宽高对应多大的latent网格。patch_size用于计算这个网格切成多少个DiT Token，两者分别对应VAE压缩和DiT切块。
vae在目标GPU上创建，采样结束后用它把latent解码成RGB帧。
model是DiT，它从checkpoint_dir加载与训练权重，随后通过eval()切换到推理模式，通过requires_grad_(false)冻结参数。采样循环中反复前向计算的是这个模型。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261126213452.png)
让并行设置作用到DiT，接入上面配置的序列并行，并完成DiT的分片。
use_usp为true时，代码换上两个支持序列并行的前向实现，use_attn_forward用于每个块的自注意力，use_dit_forward用于整个DiT，后续调用就会用上之前配置的Ulysses/Ring。
sp_size保存序列并行组的进程数，后续用它来对齐视频的token序列长度，关闭USP时它为1.
分布式进程现在dist.barrier回合，接着dit_fsdp=true会对DiT执行参数分片，否则把DiT放到self.device，最后保存sample_neg_prompt，供generate未传负向提示词时使用。
(USP Unified Sequence Parallelism，统一序列并行)

## generate:
generate把提示词编码成条件，从随机噪声触发，在潜空间里逐步生成内容，最后解码成像素帧。

提示词 → T5 → 正向、负向文本特征 ────────────┐
                                           ↓
帧数、分辨率、种子 → 初始噪声 → DiT 预测 → CFG 合并 → 采样器更新
                                   ↑                      │
                                   └────── 下一时间步 ──────┘
                                                          ↓
                                                最终 latent → VAE → RGB 帧

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261126215128.png)
将目标视频的帧数和分辨率换算成latent网格，并算出DiT所需的序列长度。
- `size` 的顺序是 `(宽, 高)`。`target_shape` 的顺序是 **`[latent 通道, latent 帧数, latent 高, latent 宽]`**。这里用 VAE 的压缩比例计算出采样要操作的网格大小。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261126215235.png)
编码提示词并生成初始噪声，准备控制内容的文本特征，以及采样起点noise.
同一个T5编码两份文本，input_prompt得到正向特征context，n_prompt得到引导基准context_null，如果n_prompt为空，那么就用保存的默认负向提示词。
t5_cpu决定在那个设别运行，CPU路径的时候编码完成将文本特征转移到GPU。走GPU的时候开启offload_model就在编码完成后把T5模型移回CPU。
seed_g控制随机数生成。randn()按target_shape创建高斯噪声。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261126215514.png)
设置采样时间步：选择求解器，生成下一阶段要遍历的timesteps。
- 外层 `with` 为后续采样启用自动混合精度，并关闭梯度记录。模型提供 `no_sync` 时使用该上下文，否则使用空上下文。
- UniPC 用 `set_timesteps()` 设置时间步。DPM++ 先用 `get_sampling_sigmas()` 算出各采样步对应的噪声尺度，再取得时间步。两条路径都会使用 `sampling_steps` 和 `shift`。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261126215620.png)
循环执行DiT预测，CFG和latent更新，从初始噪声出发，逐步更新latent。
- **每一步先做两次 DiT 前向。** 两次使用同一个当前 latent 和时间步 `t`。第一次传入正向文本特征，第二次传入负向文本特征，得到两份预测。
- **CFG 将两份预测合成一份。** 它从基准预测 `noise_pred_uncond` 出发，沿着「正向预测减去基准预测」的方向移动，`guide_scale` 控制幅度。例如 `guide_scale=1` 时，合成结果恰好等于正向预测。Wan 用这份预测表示更新 latent 所需的流速度。
- **采样器用预测更新状态。** `step()` 接收预测、当前 `t` 和当前 latent，计算下一步的 latent。进采样器时加批次维，形状从 `[16, 21, 90, 160]` 变成 `[1, 16, 21, 90, 160]`。取出后去掉批次维，再包回单样本列表。
- 最后一行把更新后的结果写回 `latents`，下一轮接着用。**整个循环保持 latent 形状不变，每步更新的是里面的数值。**

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261126215710.png)
VAE解码并返回关键帧：将采样完成的latent解码成RGB帧，返回给入口脚本。
