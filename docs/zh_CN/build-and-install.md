# 构建和安装

mugen 通常通过 `public/` 下的脚本和 `source/` 下的环境脚本使用。构建动作应在题目目录中执行。

mugen 通常通过 `public/` 下的构建脚本和 `source/` 下的环境脚本使用。

题目目录通常只包含题目本地文件：

```text
source/problem/
  gen.cpp
  std.cpp
  checker.cpp
  problem.config
```

通常**不需要**给每个题目目录复制一份 Makefile。共享的 Makefile 逻辑保留在 `public/` 下，通过辅助脚本作为固定的 `make -f ...` 入口调用。

重要规则是：

```text
构建动作必须在题目目录下运行
```

也就是说，执行构建动作前应进入类似目录：

```text
source/problem/
source/round/problem/
```

## public 构建脚本

public 脚本是普通手动入口：

```text
public/make.sh
public/make.bat
```

它们通过固定的 `make -f` 路径调用共享 Makefile 逻辑。Makefile 本身会处理你运行它时所在的题目目录。标准动作是：

```text
run
clean
install
uninstall
```

含义如下：

```text
run       编译本地 C++ 文件、准备 build 目录并运行生成器
clean     清理当前题目的构建产物
install   将生成的数据安装到 data/name/
uninstall 移除 data/name/ 下已安装的数据
```

Unix-like 示例：

```sh
cd <root>/source/problem
<root>/public/make.sh run
<root>/public/make.sh install
```

如果使用多轮目录：

```sh
cd <root>/source/round/problem
<root>/public/make.sh run
<root>/public/make.sh install
```

Windows 示例：

```bat
cd /d <root>\source\problem
<root>\public\make.bat run
<root>\public\make.bat install
```

脚本可根据实现接受更多参数，但 `run`、`clean`、`install`、`uninstall` 是标准动作。

## 输出位置

最终生成数据会安装到：

```text
data/name/
```

例如：

```text
source/aplusb/
```

应安装到：

```text
data/aplusb/
```

多轮布局例如：

```text
source/round1/aplusb/
```

默认仍按题目名安装到：

```text
data/aplusb/
```

除非你的构建脚本定义了其他命名规则。
