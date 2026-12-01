任务类型 + 文本提示 + 可选视觉素材
    ↓
generate 选择任务管线，准备输入条件
    ├─ 文生图 / 文生视频 → WanT2V
    ├─ 单图生视频       → WanI2V
    ├─ 首尾帧生视频     → WanFLF2V
    └─ 视频生成或编辑   → WanVace（先整理源视频、掩码、参考图）
    ↓
条件编码 + 初始化随机噪声
    ↓
DiT 预测更新方向 → 采样器更新潜变量 → 重复至采样结束
    ↓
WanVAE 解码 → RGB 单帧图像或多帧视频

# 函数总览
##   _validate_args

在命令行参数解析完成后，模型推理开始前执行，负责检测参数是否合法，并把缺省值直接写回args。
执行流程：
解析得到 args
    ↓
检查权重目录参数和任务名
    ↓
补齐采样步数、调度偏移和帧数 → 检查文生图的帧数
    ↓
确定随机种子 → 检查任务是否支持指定尺寸
    ↓
generate(args) 使用处理后的参数

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124203022.png)

- 先检查任务能否启动，assert检查ckpt_dir必须有值，task必须同时出现在WAN_CONFIGS和EXAMPLE_PROMPT中，这样后续就可以按任务取模型配置，也能在缺少提示词活素材时读取对应示例。
- 确定采样策略。sample_steps控制迭代次数，I2V默认40，其他都是50. sample_shift调整采样时间步的分布，通常为5.0。
- 确定生成多少帧。frame_num缺少值时，T2I直接取1，其他取81.
- 最后确定种子并校验尺寸，非负的base_seed原样保留，负值由random_randint(0,sys.maxsize)替换成一个随机非负整数。随后，SUPPORTED_SIZES给出当前任务允许的尺寸，尺寸不匹配的时候，报错会列出可选值。
调用完毕后，generate可以直接使用。

## _parse_args:

定义脚本接受哪些命令行参数，将用户输入转换成args，再调用_validate_arg做任务相关的校验和补全。

注册参数及其默认值
    ↓
parser.parse_args() 读取命令行并生成 args
    ↓
_validate_args(args) 检查任务约束、补齐默认值
    ↓
返回 args，供 generate(args) 使用

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124203715.png)

# _init_logging:

让主进程统一输出推理进度，同时保留其他进程的错误信息。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124210716.png)

generate()读取当前进程的编号rank后调用这个函数。主进程将日志门槛设置为INFO。普通进度，警告和错误都会输出到标准输出sys.stdout，每条日志带有时间，级别和消息正文。其他进程将日志门槛提升到ERROR，只输出ERROR和CRITICAL。

## generate:
已校验的 args
    → 读取进程编号，确定 GPU 和模型卸载设置
    → 按需建立 PyTorch 进程组
    → 按需配置 DiT 序列并行
    → 按需创建提示词扩写器，读取任务配置 cfg
    → 进入后续生成流程
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124213219.png)
确定当前进程负责哪张GPU。并补齐offload)model，在未指定时，单进程默认开启，多进程默认关闭。


![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124213334.png)多进程运行时让各进程绑定本机GPU并建立通信，单进程运行时检查并行选项。
torch.cuda.set_device(local_rank)设定当前进程使用的CUDA设别。dist.init_process_group()用NCCL建立GPU进程之间的通信，rank和world_size分别说明当前进程序号和组内的进程数。
单进程走else，先assert FSDP开关和序列并行度，防止脚本在单进程环境下使用多进程的配置。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124213748.png)
在已建立的进程组上，按Ulysses Ring两个维度组织参与序列并行的进程。
只要一个并行度大于1，就进入此分支。init_distributed_environment()将PyTorch进程组中的实际编号和进程总数传给xfuser。接着，initialize_model_parallel()用sequence_parallel_degree指定总并行规模，再用ring_degree和ulysses_degree指定两个维度各自的并行度。
这两步接在dist.init_process_group()之后。前一步可以让进程之间通信，后者可以确定这些进程如何参与DiT的序列并行。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124214023.png)
为后续任务分支准备可选的提示词扩写工具，以及构造Wan流水线所需的配置。
use_prompt_extend开启后，prompt_exxtend_method决定创建哪种prompt_expander，prompt_extend_model指定使用的模型。这里先创建对象，后续任务分支准备好提示词和图像后，再由主进程调用它。
is_vl是传给扩写器的视觉语言模式标志。
WAN_CONFIGS将命令行里的任务名映射为模型配置，开启Ulysses时，还要检查注意力头数cfg.num_heads能否被ulysses_size整除，使得注意力头可以均匀分配到参与Ulysses并行的进程。

Ulysses和Ring Attention都是让多张GPU合作计算同一段视频的自注意力。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124214912.png)
让参与同一次分布式推理的进程使用相同的base_seed.
rank=0把自己的种子放进列表，其他进程用NONE占位。所有进程共同调用broadcast_object_list()，广播完成后，各自列表的第一个元素都是进程0的seed。
最后一行把这个值写回args.base_seed。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124220321.png)
为T2V或T2I准备送入流水线的文本条件。分支首先确定原始文本，由用户输入就沿用，没有的时候就用示例。
开启use_prompt_extend时，进程0调用上一段创建的prompt_expander，传入原文，目标语言和种子，扩写器返回status=False时保留原文，成功时候采用prompt_output.prompt。
扩写结果以单元素列表广播，随后再取出字符串，写回args.prompt。最终参与推理的进程拿到同一份文本条件。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124220538.png)
把模型配置，权重目录和并行设置交给流水线构造函数。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124220625.png)
把最终提示词和本次采样设置传给WanT2V.generate()，取得生成结果。

后面三个和这个差不多。
- **I2V：文本 + 一张图。** `img` 为视频提供视觉条件。
- **FLF2V：文本 + 首帧 + 尾帧。** `first_frame` 和 `last_frame` 分别约束视频的起点和终点，流水线生成两者之间的过渡。
- **VACE：文本 + 可选的源视频、掩码和参考图。** 多了一步 `prepare_source()`，先把素材路径处理成生成器能接收的条件，再调用 `generate()`。
主要区别在于给模型什么条件。

![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261124221009.png)
这是generate的最后一步，这里由主进程确定文件名，再根据任务类型保存为图像或者视频。
rank=0：由主进程写文件，避免重复保存。
同时，把video整理成cache_image()或cache_video()所需的输入形状。

- **存图像。** `video` 的布局为 `[C, F, H, W]`，分别是通道、帧数、高度和宽度。T2I 的 `F=1`，所以 `squeeze(1)` 去掉帧维，再用 `[None]` 加上批次维，得到 `[1, C, H, W]`。
- **存视频。** `video[None]` 只增加批次维，保留全部帧，得到 `[1, C, F, H, W]`。`cfg.sample_fps` 指定保存后的视频播放帧率。
- 两个保存函数都开启 `normalize=True`，以 `[-1, 1]` 作为输入像素值的归一化范围。