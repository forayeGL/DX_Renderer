# DeferredRHI 设计文档

## 目标
- 使用 DX12 实现可扩展的延时渲染器。
- 线程模型模仿 UE：渲染线程驱动 RenderGraph/RenderPass，RHI 线程执行实际 API 调用。
- 架构风格与 UE 的 RHI 设计一致：高层与低层分离，可扩展管线、视椎裁剪、资源管理、RenderGraph。
- 依次落地 GBuffer、Light Pass、RenderGraph、视椎裁剪。

## 架构概览

```
Engine
 ├─ Window (平台窗口)
 ├─ RenderThread (渲染线程，组织渲染管线)
 │   └─ DeferredRenderer (延时渲染管线入口)
 │       ├─ RenderGraph (RenderPass 调度)
 │       ├─ Scene / View (场景与视图)
 │       └─ Passes (GBuffer/Light/...) 
 └─ RHIThread (RHI线程，执行 DX12 命令)
     ├─ RHI 抽象层 (RHICommandList/RHITexture/RHIPipelineState)
     └─ D3D12RHI (底层 API 封装)
```

### 线程模型
- **RenderThread**：组织渲染帧，提交 RHI 命令队列。
- **RHIThread**：串行执行所有 DX12 调用，保持 API 调用一致性。
- **命令提交**：RenderThread 通过 `RHIThread::Enqueue` 提交闭包，`Flush` 等待完成，保证帧边界。

### 模仿 UE 的分层
- **Renderer 层**：只关心渲染逻辑和管线组织。
- **RHI 层**：只提供最小 API 封装，不暴露渲染逻辑。
- **Core 层**：引擎主循环、窗口与线程管理。

## 核心抽象设计（UE 风格）

### RHI 抽象
- `RHICommandList`：封装命令列表录制，支持 Begin/End/ResourceBarrier。
- `RHITexture`/`RHIBuffer`：资源句柄抽象，隐藏 D3D12 细节。
- `RHIRenderTarget`：描述 RT/DSV 绑定。
- `RHIPipelineState`：PSO 抽象，包含 shader、blend、raster、depth。
- `RHIShader`：编译与反射信息。

### RenderGraph / Pass
- `RenderGraph`：收集 Pass，构建依赖与资源生命周期。
- `RenderPass`：`Setup(RenderGraphBuilder&)` + `Execute(RHICommandList&)`。
- `RenderGraphBuilder`：声明资源读写与外部资源导入。

### Renderer
- `DeferredRenderer`：组织 RenderGraph，添加 GBuffer/Light/Composite Pass。
- `Scene`/`View`：场景实例与视图数据（矩阵、相机、剔除结果）。

### Pipeline
- `PipelineStateCache`：缓存 `RHIPipelineState`，模仿 UE PSO Cache。
- `Material`/`ShaderPermutation`：绑定 shader 组合与资源布局。

## 目录结构
```
src/
  core/
    Engine.h/.cpp
    Window.h/.cpp
  renderer/
    RenderThread.h/.cpp
    DeferredRenderer.h/.cpp
    RenderGraph.h/.cpp
    Passes/
      GBufferPass.h/.cpp
      LightPass.h/.cpp
    Scene.h/.cpp
  rhi/
    RHIThread.h/.cpp
    D3D12RHI.h/.cpp
    RHICommandList.h/.cpp
    RHIResources.h/.cpp
    RHIPipelineState.h/.cpp
```

## 关键模块设计

### Engine
- 初始化窗口、RHIThread、RenderThread。
- 主循环驱动渲染线程 Tick。

### RenderThread
- 初始化 Renderer。
- 每帧驱动 DeferredRenderer::RenderFrame。

### DeferredRenderer
- 将延时渲染组织为多个阶段（目前为骨架）。
- 使用 RHIThread 提交 RHI 命令。

### RHIThread
- 管理一个工作线程与命令队列。
- `Enqueue` 提交闭包，`Flush` 等待当前队列清空。

### D3D12RHI
- 封装 DX12 初始化（Device/Queue/SwapChain/CommandList）。
- BeginFrame/EndFrame 作为帧边界入口。

## 计划与里程碑（Plan）

### Phase 1：GBuffer
- 新增 RHI 资源抽象：`RHITexture`/`RHIRenderTarget`。
- `GBufferPass` 写入 BaseColor/Normal/Depth。
- RenderGraph 支持 RT 资源声明与生命周期。

### Phase 2：Light Pass
- 添加 `LightPass`，从 GBuffer 读取，输出光照结果。
- `RHIPipelineState` 与 shader 绑定。
- 引入 `PipelineStateCache`。

### Phase 3：RenderGraph
- `RenderGraph` 维护 Pass DAG。
- 资源读写/导入/导出。
- 自动 pass 排序与资源别名策略（最小实现）。

### Phase 4：视椎裁剪
- `Scene`/`View`/`Primitive` 数据结构。
- `Culling` 阶段生成 DrawList。
- Pass 使用 DrawList 绘制。

## 详细设计

### GBuffer 设计
- **输入**：Scene + View + DrawList。
- **输出**：BaseColor/Normal/Depth RT。
- **Pass**：`GBufferPass::Setup` 声明 RT 资源；`Execute` 绑定 PSO + 绘制。

### Light Pass 设计
- **输入**：GBuffer 纹理。
- **输出**：LightAccum RT。
- **Pass**：全屏三角形，读取 GBuffer。

### RenderGraph 设计
- `RenderGraph::AddPass(name, setup, execute)`。
- `RenderGraphBuilder` 提供 `CreateTexture/Read/Write`。
- Pass 依赖由资源读写推导。

### 视椎裁剪设计
- `Scene` 维护可渲染对象列表。
- `View` 持有相机矩阵与裁剪体。
- `Culling` 在 RenderThread 执行，生成 `DrawList`。

## 已落地实现（当前）
- `RenderGraph` 具备 Pass 注册、编译与执行阶段，支持通过 RHI 创建纹理并管理生命周期。
- `RHI` 支持 RTV/DSV 描述符与资源状态转换。
- `GBufferPass` 与 `LightPass` 已建立 RT 绑定流程。
- `Scene` 已加入基础空间数据与简单距离裁剪，用于 DrawList 构建。
- `RHICommandList` 已提供清屏、视口与裁剪矩形接口。
- 新增交换链后备缓冲管理与 Present 状态切换。
- `Composite` Pass 将光照结果输出到后备缓冲（骨架）。
- RenderGraph 现在会记录每个 Pass 的资源读写，并在执行阶段自动做状态转换与视口设置。
- 新增 `RHIShader` 与 PipelineStateCache，占位式绑定 GBuffer/Light Pass 的 PSO。
- RenderGraph 已加入基于读写依赖的简单拓扑排序，用于 Pass 自动调度。
- RenderGraph 资源创建默认使用交换链尺寸，便于后续支持窗口缩放。
- 窗口支持 Resize 事件，RHI 线程负责 SwapChain 重建与资源重建。
- Resize 过程引入 GPU Fence 等待，避免资源仍在使用时重建交换链。
- Composite Pass 拆分为独立阶段，便于后续接入后处理链与屏幕空间效果。
- Lighting/Composite Pass 增加全屏三角形绘制入口，作为屏幕空间合成基础。
- RHI 新增 SRV 描述符堆与 BindTexture 接口，支持 Pass 绑定 GBuffer/Lighting 纹理。
- RHICommandList 增加 SRV Heap 绑定入口，RenderThread 每帧设置，确保后续采样绑定就绪。
- RHI 新增默认 RootSignature（单 SRV 表），每帧绑定，为后续采样与描述符表做好基础。
- SRV 堆已设为 shader-visible，绘制前默认绑定描述符表基址。
- BindTexture 现将纹理 SRV 复制到 descriptor table 槽位，完成 slot->描述符表映射。
- 新增 Sampler Heap 与根参数表，Lighting/Composite 可直接使用默认采样器。
- 引入内置 HLSL Shader 源码、编译器与 PSO 构建流程，GBuffer/Light/Composite 全屏链路可进行真实 PSO 绑定。
- GBuffer 现使用独立 PS（输出 BaseColor/Normal），PSO 支持深度开关配置。
- 新增 CBV/常量缓冲支持与根签名 CBV 表，Light/Composite 可使用基础参数驱动光照与曝光。
- 常量缓冲绑定改为每 Pass 显式绑定，避免全局状态污染，便于扩展更多参数块。
- 新增 Frame/View/Light/Composite 常量块，根签名 CBV 表扩展为多槽位，便于分层数据更新。

## 代码清晰性与可扩展性原则
- 抽象层只暴露最小接口，禁止跨层访问底层 D3D12。
- Pass 之间只通过 RenderGraph 资源交互。
- RHI 层提供独立的资源和命令接口，保证可替换性。
- 每个 Pass 独立文件，利于扩展。

## 构建方式
- CMake + MSVC。
- 需启用 Windows SDK 与 DX12。
