<div align="center">
  <a href=""#">
    <img src="./romfs/qgis-nx-logo.png" width="100px">
  </a>
  <h3>qgis-nx</h3>
  <p>HomeBrew QGIS that runs on the Nintendo Switch</p>
</div>

<hr>
<br>

### Summary

QGIS Nx is a homebrew application that runs on Nintendo Switch custom firmware (CFW). [QGIS](https://qgis.org) is a free, open-source geographic information system (GIS) that enables the creation, viewing, editing, and spatial analysis of map data. It is typically used on OS such as Windows, macOS, and Linux, and is available for anyone to use, including for commercial purposes. QGIS Nx is a project that implements a simplified, minimal subset of these QGIS features and attempts to run them on the Nintendo Switch operating system. Please note that there is no practical benefit to running it on the Nintendo Switch. It is merely a pastime project for an engineer.

<br>

> [!TIP]  
> A formal release date has not yet been determined. Once the core features are complete, we will issue an initial early release. Please note that since this project is open source, you can build the project files yourself to test it on actual hardware (Nintendo Switch).

<br>
<br>

### Screenie

<div align="center" style="display: flex; justify-content: center;">
  <a href="#">
    <img src="./.github/screenie/screenie01.jpg" width="400">
    <img src="./.github/screenie/screenie02.jpg" width="400">
  </a>
</div>

<br>
<br>

### Controls

Basic controls are performed using the touchpad and Joy-Con. The controls are designed to feel similar to those in typical games, so you should not need to learn any special or complex operations. The table below shows the basic control methods. Please note that some operations may experience slight delays due to map rendering. Additionally, QGIS Nx supports both touchpad controls and Pro Controller controls.

<br>

| Button | Action |
|--------|--------|
| A      | Select |
| B      | Back |
| Y      | Toggle Layer Visibility |
| D-Pad | Navigate |
| L      | Map Move |
| ZL/ZR    | Map Zoom In/Out |
| +      | Menu toggle |

<br>
<br>

### features

Below is a list of currently implemented features and features scheduled for future implementation.

#### Implemented Features

- [x] Viewing and navigating the map
- [x] Layer functionality
- [x] Coordinate reference system (CRS)
- [x] XYZ tiles for external connections
- [x] Saving project files

#### ToDo

- [ ] Reading/writing arbitrary files
- [ ] Attribute table
- [ ] Plugin-related tools

<br>

> [!WARNING]
> The project as a whole was designed by me and implemented by Codex. Since I am not very familiar with C++, there may be areas in the source code that require refactoring or contain unusual processing.

<br>
<br>

### Tech Stack

<table>
  <tr>
    <td>Language</td>
    <td>C++17, Makefile</td>
  </tr>
  <tr>
    <td>Platform</td>
    <td>Nintendo Switch</td>
  </tr>
  <tr>
    <td>Toolchain</td>
    <td>devkitPro, devkitA64, libnx</td>
  </tr>
  <tr>
    <td>UI / Rendering</td>
    <td>Plutonium</td>
  </tr>
</table>

<br>
<br>

### License

Release under the [GPL-3.0](./LICENSE)

<br>
<br>

### Author

- [Sakamochanq](https://github.com/Sakamochanq)
  - [GTP-6-Luna](https://openai.com/research/gpt-6-luna) is used to generate the code and documentation of this project.

<br>
<br>