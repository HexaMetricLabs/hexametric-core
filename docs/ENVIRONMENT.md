# Environmental Variables

## HEXAMETRIC_CLI_SOURCE

An environment variable `HEXAMETRIC_CLI_SOURCE` is defined to point at the root directory
of the codebase. To set it, run from the repository root.

```bash
source tools/envsetup.sh
```

Developers should add this command (pointing at the `.sh` file in your
filesystem) to their user `~/.bashrc` (or equivalent) file to automatically
run it at every shell instantiation.

## HEXAMETRIC_HOME

`HEXAMETRIC_HOME` is a CMake variable that you will see often around the
codebase and the documentation. By default the location is:

```bash
~/.hexametric
```

That is, a folder called `.hexametric` under the Linux user home.
