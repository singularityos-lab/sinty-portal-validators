# sinty-portal-validators

`xdg-desktop-portal-validate-icon` and `xdg-desktop-portal-validate-sound` for SintyOS, written in
Foundation: the programs xdg-desktop-portal runs on every icon and sound an application hands it,
before it shows or plays them. They take the same options, print the same results and messages, and
end with the same statuses as the C programs of xdg-desktop-portal 1.20.

Images are decoded by gdk-pixbuf and sounds probed by GStreamer's discoverer, the libraries the C
programs use, so formats and limits are judged the same way. With `--sandbox`, which the portal always passes, the
validator runs itself again in a sandbox from the
[sandbox](https://github.com/mirkobrombin/foundation-sandbox) package, with the layout the C
programs asked bubblewrap for: no network, no other processes, its own `/tmp` and `/dev`, and
`/usr` read-only. bubblewrap is not needed.

| Program | Checks |
| --- | --- |
| `xdg-desktop-portal-validate-icon` | PNG, JPEG or SVG, square, at most 512 pixels a side (4096 for SVG) and 4 MB |
| `xdg-desktop-portal-validate-sound` | one stream: WAV PCM, or Vorbis or Opus in Ogg |

## Build

Needs the gdk-pixbuf and GStreamer development libraries.

```
make build
make test
make check
make install
```

`make install` puts both programs in `/usr/libexec`, where xdg-desktop-portal looks for them when
it is built with `-Dsandboxed-image-validation=disabled -Dsandboxed-sound-validation=disabled`.

## License

GPL-3.0-only.
