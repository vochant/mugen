# Build and installation

mugen is usually used through scripts under `public/` and environment helpers under `source/`. Run build actions from the problem directory.

mugen is usually used through the build scripts under `public/` and the environment scripts under `source/`.

A problem directory normally contains only problem-local files:

```text
source/problem/
  gen.cpp
  std.cpp
  checker.cpp
  problem.config
```

You usually do **not** copy a Makefile into every problem directory. The shared Makefile logic stays under `public/`, and the helper scripts are just thin wrappers around a fixed `make -f ...` entry point.

The important rule is:

```text
run build actions from inside the problem directory
```

For example, enter one of these directories before running build actions:

```text
source/problem/
source/round/problem/
```

## Public build scripts

The public scripts are the normal manual entry points:

```text
public/make.sh
public/make.bat
```

They invoke the shared Makefile logic through a fixed `make -f` path. The Makefile itself works on whatever problem directory you run it from. The supported actions are:

```text
run
clean
install
uninstall
```

Meaning:

```text
run       compile local C++ files, prepare the build directory, and run the generator
clean     remove build products for the current problem
install   install generated data to data/name/
uninstall remove installed data from data/name/
```

Unix-like example:

```sh
cd <root>/source/problem
<root>/public/make.sh run
<root>/public/make.sh install
```

For a round layout:

```sh
cd <root>/source/round/problem
<root>/public/make.sh run
<root>/public/make.sh install
```

Windows example:

```bat
cd /d <root>\source\problem
<root>\public\make.bat run
<root>\public\make.bat install
```

The scripts may accept additional arguments depending on their implementation, but `run`, `clean`, `install`, and `uninstall` are the standard actions.

## Output location

Generated final data is installed to:

```text
data/name/
```

For example:

```text
source/aplusb/
```

should install data to:

```text
data/aplusb/
```

A multi-round layout such as:

```text
source/round1/aplusb/
```

still installs by problem name:

```text
data/aplusb/
```

unless your build scripts define a different naming rule.
