# Safe C functions inside a Fil-C program

A small [Fil-C](https://fil-c.org) program that runs three loops over a buffer. The pull request moves the loops to [Safe C](https://github.com/safe-c-project/safe-c), so they run at close to plain C speed and stay memory safe.

```
./run.sh path/to/filc-0.687
```
