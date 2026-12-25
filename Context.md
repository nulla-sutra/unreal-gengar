# Gengar Context

本文件维护 Gengar 的通用 GAS 接入职责与长期约定。Gengar 的插件定位是 **UE 原生 Gameplay Ability System 与消费方角色、蓝图和配置之间的可复用胶水层**。

## 插件定位与边界

Gengar 优先复用原生 ASC、GA、GE、GameplayCue、EffectContext 及相关生命周期，只补充消费方需要的初始化、上下文传递、组件适配和蓝图编排入口。优先通过组合组件与原生配置资产接入现有 Actor，不要求为了 GAS 配置新增玩家／NPC 基类，也不要求修改已有角色基类。

通用接入逻辑归 Gengar；角色外观、动作、输入、技能配置、伤害公式及具体关卡接线归各消费方。组件和辅助 API 不依赖消费方的角色类、资源路径或业务 Tag。新增能力应先检查原生入口，避免再建一套能力、复制、属性或表现分发框架。

当前 Cue 适配采用原生 ASC 的网络传递、原生 CueSet 的 Tag 映射和 GCN 执行，只由 Gengar 组件与 Manager 补齐 Actor 无原生 Cue 接口时的本地配置路由。组件本身不自动赋予 Actor 任何原生接口；ASC 的发现及其 Owner／Avatar 约定仍遵循原生 GAS 与现有消费方初始化流程。

## StateTree 读取 GAS 属性

在 StateTree 的数值输入上绑定 `Get Gameplay Attribute Current Value (Gengar)`，将 `AbilitySystemComponent` 绑定到要查询的 ASC，并用原生 `Attribute` 选择器指定 AttributeSet 属性。每次所属节点求值时，`CurrentValue` 读取该 ASC 在当前端的 GAS 当前值，包含已反映在该属性上的 Gameplay Effect 修正。

ASC 无效、未选择属性或 ASC 缺少对应 AttributeSet 时，输出为 `0`。因此，`== 0` 这类条件在属性缺失时也可能成立。

## StateTree 的 Gameplay Effect 消耗

`Gameplay Effect Cost (Gengar)` 用作必须通过的 AND 进入条件。绑定 `AbilitySystemComponent`，选择 `CostEffect` 并设置 `Level`（默认 1）。只在此处配置一次消耗，同一状态不要再用任务重复施加该效果。

`TestCondition` 调用 `UGengarAbilityLibrary::CanAffordGameplayEffectCost`，只检查当前资源，不预留或扣费。组件、效果、等级或所需属性集无效时返回 false。使用 Instant 效果，每种资源合并为一条加法修改器。原生预检不会提供 SetByCaller 数值，也不会执行 Execution Calculation。

状态真正进入时，条件的 `EnterState` 在同一状态的任务之前执行。服务端用 ASC 创建效果上下文并向自身施加该 GE，不再检查余额，不依赖运行中的 GA。持续状态重选不重复扣费，退出后重新进入会再次扣费。退出或后续任务失败时不退款。

使用方须保证选择与进入之间的退出逻辑、父状态任务等不会改变可用资源或消耗配置。避免 OR 分支、跳过前置检查的强制进入和转场条件。引擎按状态派发进入回调，无法根据某个 OR 分支的求值结果决定扣费。若 GE 被拒绝，条件的进入回调无法返回失败来阻止后续任务。

旧节点与实例数据通过结构体重定向迁移。新模块加载后需要重新编译并保存使用该条件的 StateTree，编译器才会记录进入回调。以上为源码约定，尚未通过新模块的运行验证。

## StateTree 向自身施加 Gameplay Effect

`Apply Gameplay Effects (Gengar)` 的 `AbilitySystemComponent` 输入可直接绑定到树的 ASC。节点在进入状态时按配置顺序构造并施加效果，保留每项的 SetByCaller 参数。服务器负责结算。客户端只有在已有可用的 GAS 预测窗口且允许预测时才施加非周期效果。

使用能力上下文的树可显式绑定 `Ability`，此时优先用该活动能力构造 Spec。两种输入都未绑定时任务失败。退出状态不会自动移除已生效的效果。

## StateTree 的 Gameplay Effect 冷却

`Gameplay Effect Cooldown (Gengar)` 用作必须通过的 AND 进入条件。绑定自身的 `AbilitySystemComponent`，选择 `CooldownEffect`，将 `Level` 设为施加等级（默认 1）。冷却 GE 使用 Has Duration，并至少授予一个标签。时长和标签均由 GE 配置。

`TestCondition` 读取 GE 的 `GetGrantedTags()`。ASC 已持有任一匹配标签时，状态选择失败。不同 GE 可通过共同授予的标签共享冷却。ASC、GE 或等级无效时检查失败。选择阶段不施加效果。

状态真正进入时，`EnterState` 在同一状态的任务之前由服务端向自身施加一次 GE。持续状态重选不刷新冷却。退出状态或后续任务失败时，已施加的冷却继续生效。不要再用任务重复施加该 GE。

避免把该条件用于 OR 分支、转场条件或跳过前置检查的强制进入。进入回调不再检查 ASC 是否持有冷却标签，也无法在 GE 拒绝应用时阻止后续任务。以上为源码约定，尚未构建或运行验证。

## GameplayCue 接入组件

`Gengar` 模块的 `UGengarGameplayCueComponent` 位于 `Source/Gengar/GameplayCues/`，是蓝图可添加的原生 ActorComponent。角色蓝图的组件模板通过唯一的 `GameplayCueSet` 字段选择共享的原生 `UGameplayCueSet` 资产；映射条目使用原生 `GameplayCueData`，不添加 `HitCueClass` 等按事件扩展的字段。

组件不实现 `IGameplayCueInterface` 或 `IAbilitySystemInterface`，不提供 `GetGameplayCueSets` 包装，不要求角色继承特定基类。它只持有 CueSet 资产引用，并在游戏世界的 `OnRegister` 中初始化其原生运行索引。

## CueSet 初始化与生命周期

原生 CueSet 的 `GameplayCueDataMap` 不参与序列化，也不在原生 DataAsset 加载时自动重建。已配置且非空的 CueSet 只有在该索引为空时才初始化：先把现有配置条目复制为原生 `FGameplayCueReferencePair`，再调用原生 `Empty`／`AddCues` 构建查找和父 Tag 索引。重复 Tag 的处理沿用原生 AddCues 语义，不另写过滤或分发算法。

CueSet 由组件的 UPROPERTY 强引用，共用同一资产的角色及同进程 PIE 世界共享该对象和原生加载缓存。组件不按角色创建 CueSet 副本，不在每次 Cue 请求中重建索引，不加载或实例化 GCN 类。索引初始化只修改已加载对象的内存数据，不标记或保存资产包；运行中不改写配置映射。

编辑器预览世界不初始化；空引用、空配置和已初始化的共享对象不执行重建。修改映射后需要重新加载 CueSet 资产，必要时重启编辑器；仅停止并再次 PIE 不保证已加载资产的索引重建。本入口不提供运行时热改、自动修复或动态 Tag 注册后的重建机制。

## ASC 与网络边界

组件不 Tick，不复制组件状态，不创建或初始化 ASC，不处理伤害、Health、输入、RPC 或网络预测。现有 ASC 仍由原生 GAS 的 Actor 接口／组件查找和消费方的初始化流程提供；本组件不改变 ASC 的 Owner／Avatar 或 PlayerState 归属。

能力与 Cue 的网络传递继续由原生 GAS 负责；CueSet 是每端加载的本地表现配置，不是额外的网络状态。组件不限于 `GameplayCue.Hit`，也不注册或硬编码任何业务 Tag。

## GE 自然到期的权威 Cue

`UGengarGameplayEffectComponent_ExecuteAuthorityCueOnExpiry` 用于有时限的 GE。每个活跃效果在服务端订阅一次自身的移除事件。刷新同一个效果会保留订阅。自然到期时，组件将该效果的上下文传给仍持有该效果的 Avatar，本地派发一次配置的 `CueTag`（`Executed`）。专服仅对此次派发使用 `IgnoreSuppression`，仍遵守 ASC 和全局的显式 Cue 禁用设置。

取消流程应通过 GAS 移除活跃 GE。GAS 将主动移除标为提前结束，组件据此跳过派发。GA 结束与 GE 到期具有各自的生命周期。消费方的 Cue 处理器负责后续行为及其复制。

## CueManager 组件路由

`UGengarGameplayCueManager` 覆写原生 `RouteGameplayCue(AActor*, FGameplayTag, EGameplayCueEvent::Type, const FGameplayCueParameters&, EGameplayCueExecutionOptions)`，消费原生 GAS 已传递、抑制与翻译后的事件。目标 Actor 已实现原生 `IGameplayCueInterface`，或传入 `IgnoreInterfaces` 时，直接使用原生路由，不再分发给组件。

其他目标仅在恰好一个有效且已注册的 `UGengarGameplayCueComponent` 提供有效原生 CueSet，且该 Set 的原生索引为本次 Tag 找到有效条目时，使用本地映射。子 Tag 沿用原生索引建立的父 Tag 匹配；组件不存在、组件不唯一、配置或索引无效、无本地映射时，完整回退原生 Super 路由。不扫描其他 Actor，不创建每请求状态，也不在分发中重建索引。

本地映射优先于同一次全局 Notify。Manager 先用 `IgnoreNotifies` 调用原生路由保留通知、诊断和回放更新，再在明确目标世界上下文中调用原生 `CueSet.HandleGameplayCue`；组件路由本身不实例化 GCN，也不替换原生加载、Actor Cue 生命周期或父 Cue 执行。原生 `OnGameplayCueRouted` 回调在本地播放前执行，看到的是本次 Super 调用使用的 Options（本地映射路径增加了 `IgnoreNotifies`）。`IgnoreNotifies` 与原生角色接口 CueSet 路径一致，只屏蔽全局 Notify；`IgnoreInterfaces` 同时停用本组件路由。

是否采用本地路由由原生索引是否存在映射决定，不以 `HandleGameplayCue` 的返回值决定。类尚未加载时，原生异步加载可以排队并返回 false，此时仍不回退全局，避免重复播放。全局及角色原生接口的其他行为仍交给引擎。

Manager 使用作用域保护保存并恢复原生 `CurrentWorld`，包括回退 Super 的路径；本地执行前核对目标与世界有效、世界未拆卸，且路由通知后目标没有跨世界。嵌套 Cue 与同进程多世界不借用另一个目标的世界；异步完成后的世界与目标检查仍由原生 CueManager 负责。

## 实施与验证状态

组件与 Manager 的 C++ 源码已完成。消费方在完整构建后，通过原生 `GameplayAbilitiesDeveloperSettings.GlobalGameplayCueManagerClass` 选择 `/Script/Gengar.GengarGameplayCueManager`，再冷启动编辑器／程序；仅改配置不会替换已经创建的 Manager 实例。角色蓝图添加一个组件并选择原生 CueSet，GE 使用共享语义 Tag。仅添加组件、但未启用 Manager，不会自动得到组件路由。角色专用 GCN 应通过各自 CueSet 引用，避免再作为同语义 Tag 的全局处理器扫描。

Gengar 已在模块规则中公开依赖 Engine／GameplayAbilities／GameplayTags，并在插件描述中声明 GameplayAbilities。组件与路由不要求修改引擎或消费方角色基类；角色资产和项目配置由消费方接线，插件本身不登记消费方扫描路径、伤害数值或专用 Tag。

2026-11-13：消费方完成完整构建后，已冷启动核对实际 Manager 类型，并以 Dedicated Server＋双客户端 PIE 验证组件引用的共享原生 CueSet 路由。三次受控命中中，GE 权威属性变化在两客户端一致；前两次采样的每次客户端受击均只播放一个随机 Section 后结束。全局 CueSet 为空时本地映射仍可执行，未观察到重复表现。具体角色、资源、数值和输入证据由消费方文档维护。本次没有再次编译 C++ 或使用 Live Coding；异步冷加载竞争、Actor 型持续 Cue、原生接口回退、独立进程／打包及高并发性能未作运行验收。
