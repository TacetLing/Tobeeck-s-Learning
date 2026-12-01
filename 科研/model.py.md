WanModel是Wan的视频扩散Transformer主干，每次forward接受当前扩散步的视频latent，时间步和条件特征，输出该扩散步在视频latent网格上的预测张量。

视频 latent x + 可选的条件视频 y
    → 3D Patch Embedding → 展平、补齐 → 视频 token
                                           ↓
扩散时间步 t → 正余弦编码 → e0 ────────→ Transformer Block × num_layers
                              │            ↑
                              │       文本 token + 可选的图像 token
                              │            ↓
                              e ──────→ 输出头 Head
                                           ↓
                                      Unpatchify
                                           ↓
                              每个样本的本步 latent 预测


# sinusoidal_embedding_1d:
扩散时间步编码，把每个样本的扩散时间步t从一个标量编码成定长的向量，供后续的时间嵌入网络使用。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261129145430.png)

- 顶部的__all__声明模块导出的类为WanModel，两个常量用于后面的条件分支，分别表示文本段的512个token和首尾帧合计的514个图像token。
- 在forward中，position接受的实际是[B]形状的t，每个元素是一个样本的扩散时间步。dim接收self.freq_dim，默认是256.每个频率会产生一个余弦值和一个正弦值，所以只需要准备half=dim//2个频率，并要求dim是偶数。
- torch.outer让每个时间步乘上所有频率，得到[B,half]的sinusoid。同一个t在高频分量上相位变化快，在低频分量上相位变化慢，因此编码可以在不同尺度上反映时间步的变化。
- 代码把全部cos分量放在前半段，全部sin分量放在后半段，得到[B,dim]的固定编码。函数内部用float64计算，调用处改为float32，由self,time_embedding映射成[B,self.dim]的时间条件向量e。

## rope_params:
生成RoPE的旋转系数表，为视频token的位置预先计算旋转系数，供后续rope_apply旋转注意力中的Q和K。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261129151219.png)

- 刚才的t表示每个样本所处的扩散阶段，这里的位置由torch.arange(max_seq_len)生成，在Wan中对应视频patch网格某一轴上的坐标。RoPE每两个实数通道为一组进行旋转，所以dim必须是偶数，一共需要dim//2个频率。
- 用外积计算出每个位置的旋转角度，是位置 * 频率。
- torch.polar把每个角度a转成单位复数cos(a)+u * sin(a)，表的形状仍然是[max_seq_len,dim//2]，后续rope_apply取出视频token对应位置的系数，与QK的成对通道相乘，旋转就发生在这一步。


## rope_apply:
把RoPE旋转实际应用到每个token。根据每个视频token在patch网格上的坐标，从rope_params建好的表中取出旋转系数，并将它应用到Q和K上。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261129154450.png)

- 把通道对分给时间，高度，宽度三个轴。这里的x是传进来的Q或者K，形状为[B,L,n,d]，其中n是头数，d是每个头的通道数。每两个通道组成一对，因此每个头有c=d//2对。freqs.split(...)按列取回三个轴各自的系数表。
- 取出有效token，把它们的特征两两配对。grid_sizes[i]给出当前样本的patch网格大小(f,h,w)，所以前f* h * w个token有对应的网格坐标。view_as_complx把每对实数通道(a,b)视为一个复数a+bi，于是x_i的形状变为[seq_len,n,c]。
- 用expand给每个网格位置配齐三个轴的系数。以时间轴为例，view(f,1,1,-1)先保留时间坐标，再用expand把同一时间坐标的系数分给该事件平面上的所有高宽位置，三个轴都这样展开后，再沿通道对拼接。最后按视频token的展平顺序得到freqs_i，形状为[seq_len,1,c]。
- 执行旋转并恢复形状。x_i * freqs_i是真正发生旋转的一行。每对通道作为一个复数，乘上由其位置决定的旋转系数，freqs_i中间的1让同一组位置系数广播给所有注意力头，随后代码还原成实数通道，拼回补齐的token，最终返回形状为[B,L,n,d]的float32张量。

# WanRMSNorm:
用均方根归一化token特征，按每个token自己的特征幅度做缩放，让不同token的向量处在更一致的数值尺度上。Wan在启用qk_norm时，用它处理投影后的Q和K。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261129155843.png)
- 给每个token算出一个幅度，x的形状是[B,L,C]，分别表示样本数，token数，通道数。x.pow(2)……这部分只在最后的通道维上求平方平均，得到[B,L,1]，也就是说，每个token都用自己的C个通道来算这个数。
- 用这个幅度缩放整条向量。torch.rsqrt求的是平方根的倒数，所以乘上它相当于除以均方根。eps让分母特征接近全0时保持稳定。
- 让模型学习各通道该放大多少，self.weight有C个可学习参数，每个通道一个，初始全为1。forward先用float32做归一化，再将归一化结果转回输入类型，最后乘上这组通道的权重。整个模块的输出形状仍然是[B,L,C]。

# WanLayerNorm:
按通道标准化每个Token，对每个token的特征先减均值，再按标准差缩放，使得它每个通道处在统一的数值尺度上。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261129160743.png)

- 实际归一化由nn.LayerNorm完成。dim对应输入[B,L,C]的最后一维C。父类对每个token单独计算其通道均值与方差，再执行(x-均值)/sqrt(方差+eps)。eps用来稳定分母。
- elementwise_affine决定是否带可学习参数。默认False时，模块只执行上面的标准化。设为true后，父类会为每个通道增加一个可学习的缩放和偏移。


# WanSelfAttention:
让同一视频里的Token交换信息，让每个视频token根据自己的查询向量，从同一视频的有效token中汇集信息。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261129163018.png)
- 同一份x生成QKV，并拆成多个头。QKV先经过WanRMSNorm，然后各自通过.view(b,s,n,d)拆头。
- 在匹配前给Q和K加入位置。rope_apply根据grid_sizes找到每个token的时空坐标，再用freqs旋转它的Q和K。这样，后续的Q-K匹配分数能体现两个token的相对位置。
- flash_attention算出每个token从哪里取信息，在每个头里，一个token的Q会和注意力范围内的各个token的K计算匹配分数，分数经过softmax转换成权重，再用这些权重对各token的V做加权求和，得到该token更新后的特征。k_lens告诉注意力每个样本有多少个有效键值位置，window_size控制可关注的范围。
- 把多个头的结果拼回一个token向量。x.flatten(2)合并头数和每头通道数。最后self.o用一次线性投影融合各头的结果，输出仍然是[B,L,dim]。

#  WanT2VCrossAttention:
让视频token读取文本条件，让每个视频的token根据自身特征，从提示词中的文本token提取相关信息。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261129164944.png)

- 投影层由父类初始化。继承了WanSelfAttention的init，所以创建实例的时候，父类会给它擦黄健q,k,v,o等。
- Q来自视频，K和V来自文本。self.q(x)把每个视频token变成查询，self.k(context)和slef.v(context)把每个文本token变成可匹配的键和可取回的内容。拆头后，Q是[B,L1,n,d]。K和V是[B,L2,n,d]。.view中的-1会根据各自的输入的长度推断出视频长度L1或文本长度L2。
- 每个视频token对文本内容做一次加权汇集。
- 输出位置由Q决定，每个视频Q取回一个向量，flatten(2)合并各头。self.o再做一次线性投影，最终得到[B,L1,C]的结果，供Transformer Block加回视频主干。

# WanAttentionBlock:

把注意力模块组装成一层Transformer。
## init:
组装三个子层。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261129170053.png)
- norm1和self_attn负责视频内部的信息交换，norm1先标准化视频特征，随后自注意力让视频token彼此读取信息，这里的qk_norm控制的是注意力模块内部对投影后的QK做RMSNorm。
- norm3和cross_attn负责读取生成条件。cross_attn_type通过字典选出交叉注意力类。
- norm2和ffn负责逐token变换特征。FFN先把每个token从dim维扩展到ffn_dim，经过GELU，再投影回dim。

## forward:
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261129170332.png)

- x是一路更新的视频特征，它的形状是[B,L,dim]。自注意力用seq_lens确定每个样本的有效token长度，用grid_sizes和freqs给Q和K应用三维RoPE。交叉注意力则从context读取条件，context_lens在提供时指定有效条件长度。
- e和self.modulation一起决定当前层怎么处理扩散步。


# Head:
把每个patch token转成预测值。把最后一个Transformer Block输出的token转成patch内各位置的预测值，供unpatchify拼回视频latent网格。
![](../%E9%99%84%E4%BB%B6/Pasted%20image%2020261130214449.png)
- 先确定每个patch中要预测多少个数。self.out_dim记录的是patch内单个位置的输出通道数。一个patch_size=(1,2,2)的patch有4个位置，如果每个位置有16个输出通道，那么整个patch就要预测4 * 16=64个数。因此nn.Linear要把每个token从dim维投影到64维。
- 用当前扩散时间步生成两组调制系数。传给Head的e是主模型中的time_embedding直接生成的[B.dim]向量。unsqueeze把它变成[B,1,dim]，再与输出头自己的[1,2,dim]可学习参数叠加，得到[B,2,dim]。chunk把它拆成两组，e[0]用于偏移，e[1]用于缩放。
- 先调整特征，再做输出投影。先是self.norm(x)归一化，乘上(1+e[1])调整各个通道的幅度，再加上e[0]，最后交给self.head。