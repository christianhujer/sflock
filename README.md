# sflock

Simple file locking command.
This is like flock, just simpler.

Usage: `sflock LOCKFILENAME COMMAND...`
For example: `sflock libfoo.a.lock ar rcs libfoo.a foo1.o`

## Building and Installing

To build sflock:
```sh
make
```

To install sflock:
```sh
sudo make install
```

Per default, sflock will install with the `PREFIX=/usr/local`.
To install in a different directory tree, pass `PREFIX=…`, for example:

```sh
sudo make install PREFIX=/usr/
```
