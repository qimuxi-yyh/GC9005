# eclipse.py 分析文档

## 概述

`eclipse.py` 是 RT-Thread 工具链中的 Eclipse/CDT 项目生成器，由 `scons --target=eclipse` 调用。负责生成和维护 RT-Thread Studio 需要的 `.cproject`、`.project` 等配置文件。

## 调用入口

`building.py:941-942` → `TargetEclipse(Env, reset_project_config, pro_name)`

```python
if GetOption('target') == 'eclipse':
    from eclipse import TargetEclipse
    TargetEclipse(Env, GetOption('reset-project-config'), pro_name)
```

---

## 核心函数

### 1. TargetEclipse() (line 562-620)

**总入口函数**，按顺序执行以下步骤：

| 步骤 | 操作 | 触发条件 |
|------|------|---------|
| 1 | `rt_studio.gen_cproject_file()` — 生成 `.cproject` | 文件不存在时 |
| 2 | `rt_studio.gen_project_file()` — 生成 `.project` | 文件不存在时 |
| 3 | `rt_studio.gen_projcfg_ini_file()` — 生成 `.settings/projcfg.ini` | 文件不存在时 |
| 4 | `rt_studio.gen_org_eclipse_core_runtime_prefs()` — 生成 runtime prefs | 文件不存在时 |
| 5 | `rt_studio.gen_makefile_targets()` — 生成 `makefile.targets` | 文件不存在时 |
| 6 | `ProjectInfo(env)` — 收集项目信息 | 每次执行 |
| 7 | `UpdateProjectStructure(env, prj_name)` — 更新 `.project` | 每次执行 |
| 8 | `GenExcluding(env, project)` — 计算排除路径/文件 | 每次执行 |
| 9 | `UpdateCproject(env, project, excluding, reset, prj_name)` — 更新 `.cproject` | 每次执行 |

**关键设计**：1-5 步只在文件不存在时生成（首次创建），6-9 步每次执行（增量更新）。

---

### 2. HandleToolOption() (line 174-358)

**`.cproject` 中工具链选项的同步核心**。从 SCons 环境变量中读取实际编译/链接参数，写回 `.cproject` 的 XML 选项中。

#### 处理的选项类型

| 选项 | .cproject ID 匹配模式 | 数据来源 | 处理方式 |
|------|----------------------|---------|---------|
| 编译器 include paths | `compiler.include.paths` / `compiler.option.includepaths` / `compiler.tasking.include` / `assembler.include.paths` | `project['CPPPATH']` | 清除旧的 → 写入新的 |
| 编译器 include files | `compiler.include.files` / `compiler.option.includefiles` | `rtconfig_preinc.h` | 生成预包含文件 → 写入引用 |
| 编译器 defines | `compiler.defs` / `compiler.option.definedsymbols` | `project['CPPDEFINES']` | 合并写入 |
| 链接器 scriptfile | `linker.scriptfile` | `env['LINKFLAGS']` 中 `-T` 后的值 | 转换为 Eclipse 路径格式 |
| 链接器 script (STM32Cube) | `linker.option.script` | `env['LINKFLAGS']` | 设置路径 |
| 链接器 nostartfiles | `linker.nostart` | `env['LINKFLAGS']` 是否包含 `-nostartfiles` | 同步 true/false |
| 链接器 newlib-nano | `linker.usenewlibnano` | `env['LINKFLAGS']` 是否包含 `--specs=nano.specs` | 同步 true/false |
| 链接器 libs | `linker.libs` | `env['LIBS']` | 清除旧的 → 写入新的 |
| 链接器 lib paths | `linker.paths` | `env['LIBPATH']` | 清除旧的 → 写入新的 |

#### 数据流

```
rtconfig.py → env['LINKFLAGS'] / env['LIBS'] / env['LIBPATH']
                                        │
                              HandleToolOption()
                                        │
                              .cproject XML 选项
                                        │
                              Eclipse managed build
                                        │
                              Debug/subdir.mk (编译命令)
```

#### 修复历史（本项目）

| 问题 | 修复位置 | 说明 |
|------|---------|------|
| assembler include paths 不同步 | line 199 | 增加 `'assembler.include.paths'` 匹配 |
| 链接脚本路径使用绝对路径 | line 297 | 增加 `RelativeProjectPath()` 转换 |
| `usenewlibnano` 从未被同步 | line 319-324 | 新增从 `LINKFLAGS` 同步 nano 配置 |

---

### 3. RelativeProjectPath() (line 463-497)

**路径转换核心**。将绝对路径转为 Eclipse 项目相对路径。

#### 转换规则

```
输入: D:\git\...\GC9005LIB\projects\GC9005_CPU0\xxx
      ├─ starts with BSP_ROOT? → 相对 BSP_ROOT 的路径
      └─ 否
      
输入: D:\git\...\GC9005LIB\rt-thread\xxx
      ├─ starts with RTT_ROOT? → "GC9005LIB/rt-thread/" + 相对 RTT_ROOT
      └─ 否

输入: D:\git\...\GC9005LIB\board\xxx  (gc9005_root 匹配)
      └─ starts with gc9005_root? → "GC9005LIB/" + 相对 gc9005_root

兜底: 尝试相对 BSP_ROOT，否则返回原路径
```

**注意**：此函数路径转换逻辑与 `.project` 中 linked resources 的映射关系紧密耦合。

---

### 4. IsRttEclipsePathFormat() (line 148-152)

**路径格式识别**。识别两种 Eclipse 路径格式：

| 格式 | 示例 | 来源 |
|------|------|------|
| 单斜杠 | `"${workspace_loc:/${ProjName}/GC9005LIB/...}"` | `ConverToRttEclipsePathFormat()` 生成 |
| 双斜杠 | `"${workspace_loc://${ProjName}//rt-thread/...}"` | `.cproject` 初始模板 |

用于 `HandleToolOption` 中清理旧路径时判断哪些是 RTT 管理的路径。

---

### 5. GenExcluding() (line 394-460)

**计算排除列表**。收集所有参与构建的目录，对比全部源码目录，找出不需要编译的目录和文件。

返回格式：如 `//GC9005LIB/drivers/drv_adc.c|//GC9005LIB/drivers/drv_audio.c|...`

写入 `.cproject` 的 `sourceEntries/entry@excluding` 属性。

---

### 6. UpdateCproject() (line 529-559)

**`.cproject` 写入入口**：
1. 遍历所有 `cconfiguration`（Debug/Release）
2. 调用 `HandleToolOption()` 更新工具链选项
3. 调用 `HandleExcludingOption()` 更新排除列表
4. 更新 `refreshScope` 的 `workspacePath`

---

## 路径格式说明

| 格式 | 含义 | 示例 |
|------|------|------|
| `rtt_path_prefix` | `"${workspace_loc:/${ProjName}/` | Eclipse workspace 绝对路径（带虚拟文件夹 GC9005LIB） |
| `rtt_path_prefix_v2` | `"${workspace_loc://${ProjName}//` | Eclipse 项目相对路径（旧模板格式） |
| `ConverToRttEclipsePathFormat(x)` | `rtt_path_prefix + x + '}"'` | 将项目相对路径包装为 Eclipse 格式 |
| `rtt_lib_flag` | 5 个空格 | RTT 管理的库标记，用于区分手动添加的库 |

---

## 关键变量

| 变量 | 值 | 说明 |
|------|-----|------|
| `MODULE_VER_NUM` | 6 | 模块版本号 |
| `source_pattern` | `['*.c','*.cpp','*.cxx','*.cc','*.s','*.S','*.asm','*.cmd']` | 源码文件扩展名 |
| `rtt_path_prefix` | `"${workspace_loc:/${ProjName}/` | 新路径格式前缀 |
| `rtt_path_prefix_v2` | `"${workspace_loc://${ProjName}//` | 旧路径格式前缀 |
| `rtt_lib_flag` | 5 个空格 | RTT 管理的库标识 |
| `BSP_ROOT` | `.../GC9005LIB/projects/GC9005_CPU0` | 从 SConstruct 传入 |
| `RTT_ROOT` | `.../GC9005LIB/rt-thread` | 从 SConstruct 传入 |
