# sflock

Simple file locking command.
This is like flock, just simpler.

Usage: `sflock LOCKFILENAME COMMAND [ARGS]...`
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

By default, sflock will install with the `PREFIX=/usr/local`.
To install in a different directory tree, pass `PREFIX=…`, for example:

```sh
sudo make install PREFIX=/usr/
```

## Documentation

For full documentation, consult the man page.
```sh
man ./sflock.1
```
or, when installed,
```sh
man sflock
```
