<div align="center">
  <h3>qgis-nx</h3>
  <p>Developing QGIS Nx from scratch (built from the ground up, no porting).</p>
</div>

<hr>
<br>

<div align="center">
  <a href=""#">
    <img src="./.github/screenie/screenie.png" width="500px">
  </a>
</div>

<br>
<br>

> [!WARNING]
> This is an unofficial, fan-made project built from scratch,  
> and is not affiliated with, endorsed by, or connected to the official QGIS project.

<br>

### SD Card Layout

`make` builds a copy-ready folder at `qgis-nx/`:

```text
qgis-nx/
├── qgis-nx.nro
├── cache/   # downloaded map tiles
├── import/  # input datasets such as Shapefiles
└── extract/ # extracted input data
```

Copy this folder to `sdmc:/switch/qgis-nx/`. The application stores its project, tile cache, imports, and extracted data there, and creates the directories at startup when missing.

<br>

### Diagram

```mermaid
flowchart TD
    SwitchUser((Switch user))

    subgraph APP_RUNTIME ["APPLICATION RUNTIME"]
        direction TB
        RuntimeEntry["Runtime entry<br/>main.cpp"]
        AppLifecycle["Application lifecycle<br/>MainApplication.c..."]
    end

    subgraph DEVICE ["DEVICE SERVICE"]
        direction TB
        JoyConLED["Joy-Con LED control<br/>JoyConLedController.c..."]
    end

    subgraph UI ["USER INTERFACE"]
        direction TB
        subgraph UI_ROW [" "]
            direction LR
            SplashScreen["Splash screen<br/>SplashScreen.cpp"]
            HomeScreen["Home screen<br/>HomeScreen.cpp"]
        end
        SplashLogo["Splash logo asset<br/>romfs/"]
    end

    Plutonium["Plutonium renderer"]
    SwitchHID["Switch HID/Hidsys"]

    SwitchUser --"launches"--> RuntimeEntry
    SwitchUser --"navigates tabs"--> HomeScreen

    RuntimeEntry --"loads and shows"--> AppLifecycle

    AppLifecycle --"creates"--> Plutonium
    AppLifecycle --"starts, updates, stops"--> JoyConLED
    AppLifecycle --"creates and loads"--> SplashScreen
    AppLifecycle --"updates progress"--> SplashScreen
    AppLifecycle --"creates"--> HomeScreen
    AppLifecycle --"switches layout"--> HomeScreen
    AppLifecycle --"exit callback"--> AppLifecycle

    JoyConLED --"controls pad LEDs"--> SwitchHID
    SplashScreen --"loads image"--> SplashLogo

    classDef user fill:#e6e6fa,stroke:#9370db,stroke-width:2px
    classDef runtime fill:#d0e0f0,stroke:#666699,stroke-width:1px
    classDef device fill:#d0f0e0,stroke:#669966,stroke-width:1px
    classDef ui fill:#f0e0d0,stroke:#aa8866,stroke-width:1px
    classDef external fill:#e6e6fa,stroke:#9370db,stroke-width:1px

    class SwitchUser user
    class RuntimeEntry,AppLifecycle runtime
    class JoyConLED device
    class SplashScreen,HomeScreen,SplashLogo ui
    class Plutonium,SwitchHID external

    style UI_ROW fill:none,stroke:none,stroke-width:0px
```

<br>

### License

Release under the [GPL-3.0](./LICENSE)

<br>

### Author

Sakamochanq

<br>
