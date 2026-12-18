# 缩略图 · 本地图库

[进度](progress.md) · [任务 G1–G5](硬件能力矩阵.md) · [版本记录](CHECKPOINT.md)

沿用实际桌面入口 `org.gnome.gthumb`、[gThumb 4.0.3](https://github.com/GNOME/gthumb/tree/4.0.3) 和现有查看、编辑、文件夹功能。发布源码、补丁和模型分别管理，不打包本机私有数据。源码在 `private/build/tb522fu-loom7/gthumb-hdr/gthumb-4.0.3/`，识别与索引工具在 `gallery/`。
**优先级：硬件修复之后。** 继续复用 gThumb 的查看器、素材、导航和编辑逻辑；先对照 Android 与 iPad 图库的手势。时间线、相册、人物、分类可触摸跟手横滑，保留各页位置；大图横滑换片，与缩放、拖图和边界返回协调。分组进入、返回、切换都有过渡；取消、斜滑、纵向滚动、多指和减弱动画单独验。GTK3/4、libadwaita、图库与查看器按主机 Matugen 链路跟随壁纸，验运行中变色与还原，不用独立静态主题。


## 验收次序

1. **G1、G2**：无参数打开按本地拍摄日期倒序；相册只显示有图的目录，最新图作封面。显式打开仍进原查看器。目录变更、迁移、失联、重复文件名、异常图片单独核对；不自动扫整个主目录。
2. **G4**：用户主动启用才分类。标准模式按新增图片一张一张处理；全量可以四张一组，尾批不造图片，空闲退出。区分解码、建图、热推理和整体耗时；同时核实常驻内存与空闲电源域。没有可比的电源采样时不宣称省电。
3. **G3**：本地匿名分组与修正独立选择，不用登录模板、不启用人脸认证。仅用允许的样本和权重。照片变动时清理向量，关闭识别与删除数据分开。
4. **G5**：普通 JPEG、带增益图 JPEG 各验窗口、聚焦全屏、切回普通图片。分别记录解码元数据、GTK 色彩状态、Wayland surface、DRM 输出与物理显示。外部 `hdrview` 不记入应用内通过。

## 选择依据

- 飞牛参考只取导航和界面组织。访问时提示登录失效，没有拿到私有图库、后台算法或模型。参考 [Denial 相机库](https://github.com/denialwm/denial-apps/blob/main/apps/camera/src/library.rs) 的缩略图与原图分离；它只处理相机目录，不是现成的跨目录图库。[Fotema](https://github.com/blissd/fotema)、[Koko](https://apps.kde.org/koko/) 可对照人物与时间组织，不替换现有入口。
- 选择 [TinyCLIP ViT-8M/16](https://huggingface.co/wkcn/TinyCLIP-ViT-8M-16-Text-3M-YFCC15M/tree/a2a8c6eaa2549ad66eb7c31b85022bf58273a26c)，模型卡 MIT。主机预生成 26 组中文分类对应的英文提示向量；设备只需要图像编码器和向量。公开样本猫、咖啡、宇航员首项分别是宠物、饮品、人物；火箭首项是夜景，不能将此小样本当准确率。
- [MobileCLIP 模型许可](https://github.com/apple/ml-mobileclip/blob/main/LICENSE_MODELS) 限研究，未选为日用模型。[InsightFace 模型](https://github.com/deepinsight/insightface/tree/master/model_zoo) 仅供本地非商业研究验证，不默认分发。运行环境与权重可再分发性分别核对。
- [Ultra HDR 样本](https://github.com/MishaalRahmanGH/Ultra_HDR_Samples) 用于查看器链路；[Greg Benz](https://gregbenzphotography.com/hdr/#tests) 只用于浏览器路径，网页加载成功不代表输出已切换。
