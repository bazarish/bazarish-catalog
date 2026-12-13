# bazarish-catalog

A standalone node of the Bazarish catalog: the searchable list of public bots and
groups. It keeps the whole catalog, checks every listing it takes, reconciles with
other nodes and answers searches over I2P. It holds no account and publishes
nothing of its own. The protocol is `Catalog.md` in the protocol documents.

Every `bazarish-bot` host with a public account runs the same node; this program
is that node alone, for hosts that keep one up at all times.

## Build

```
git submodule update --init --recursive
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
```

Needs OpenSSL, SQLCipher with FTS5, ICU and Boost, as `common` lists them.
`packaging/deb/build.sh <out-dir>` builds, tests and packs a Debian 13 package.

## Run

```
bazarish-catalog [--sam <host:port>] [--state <dir>]
```

- `--state`: where the node key (`node.key`), the catalog (`catalog.db`) and the
  router (`i2p/`) are kept; `/var/lib/bazarish-catalog` by default. A missing key
  is made at the first start.
- `--sam`: reach I2P through a running router's SAM bridge. Without the built-in
  router the node runs no DHT and finds other nodes through trackers alone.

The log names the node's address, `<b32>#<fingerprint>`.

## Licence

GPL-3.0, see `LICENSE`.
