<div align="center">
  <h3>qgis-nx</h3>
  <p>Developing QGIS Nx from scratch (built from the ground up, no porting).</p>
</div>

<hr>
<br>

<div align="center">
  <a href=""#">
    <img src="./.github/screenie/screenie.gif" width="500px">
  </a>
</div>

<br>
<br>

> [!WARNING]
> This is an unofficial, fan-made project built from scratch,  
> and is not affiliated with, endorsed by, or connected to the official QGIS project.

<br>

### SD Card Layout

`make` builds a copy-ready folder at `sdmc/qgis-nx/`:

```text
qgis-nx/
├── qgis-nx.nro
├── cache/   # downloaded map tiles
├── import/  # input datasets such as Shapefiles
└── export/  # exported data
```

Copy this folder to the SD card root. The application also creates these directories at startup when missing.

<br>

### License

Release under the [GPL-3.0](./LICENSE)

<br>

### Author

Sakamochanq

<br>