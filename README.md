
```markdown
# SigmaHub v2

<div align="center">

![Version](https://img.shields.io/badge/version-2.0-blue)
![Platform](https://img.shields.io/badge/platform-Windows-0078ff)
![C++](https://img.shields.io/badge/C++-17-00599C)
![Qt](https://img.shields.io/badge/Qt-6-41CD52)
![License](https://img.shields.io/badge/license-MIT-green)

**Professional mouse automation tool for Windows**

</div>

## 📋 Description

SigmaHub is a desktop application for creating, recording and playing back mouse movement macros. Designed for automating repetitive tasks, testing UI, and mouse movement simulation with high precision.

## ✨ Features

### 🎯 Macro Editor (Classic Mode)
- Step-by-step macro builder with visual editor
- Adjustable Y-axis (vertical) and X-axis (horizontal) movement
- Configurable shot count and delay between steps
- Left/right direction toggle
- Save/load macros in Lua format

### 📹 Recording Mode
- Real-time mouse movement capture
- Adjustable recording sensitivity (1x - 2x)
- Visual pattern display on interactive graph
- Start/stop with customizable hotkey (default: F5)
- LMB/RMB requirement toggle

### 🖱️ Interactive Pattern Editor
- Zoom in/out with mouse wheel
- Pan with middle mouse button
- Drag points to adjust trajectory
- Right-click to delete points
- Insert new points between existing ones
- Undo with Ctrl+Z

### ⚡ Macro Execution
- Multi-threaded playback with WinAPI SendInput
- Humanization algorithm for natural movement
- Smooth interpolation with sub-pixel accuracy
- Real-time start/stop with hotkeys
- Progress tracking

### ⌨️ Hotkey System
- Bind any macro to a global hotkey
- Support for modifier keys (Ctrl, Alt, Shift)
- Toggle macro on/off with same hotkey
- Visual feedback when macro is active

### 🎨 User Interface
- 3 themes: Classic (Blue), Neo (Green), AMOLED Onyx
- Bilingual support: English / Русский
- Transparent overlay widget with drag support
- Slide-out settings panel
- Animated transitions

### 🔐 Security
- License validation via Google Sheets
- Hardware-based activation
- Remember Me functionality
- Expiration date tracking

## 🛠️ Tech Stack

| Technology | Purpose |
|------------|---------|
| **C++17** | Core language |
| **Qt6** | GUI framework |
| **WinAPI** | Low-level mouse input |
| **DXGI/DirectX11** | Screen capture (in development) |
| **QHotkey** | Global hotkey handling |
| **CMake** | Build system |

## 📦 Requirements

- Windows 10/11 (64-bit)
- [Visual Studio 2019/2022](https://visualstudio.microsoft.com/) or [MinGW-w64](https://www.mingw-w64.org/)
- [CMake 3.14+](https://cmake.org/download/)
- [Qt6](https://www.qt.io/download) with components:
  - Qt6::Widgets
  - Qt6::Network
- [OpenCV](https://opencv.org/) (optional, for future features)

## 🚀 Installation

### Build from source

```bash
# Clone repository
git clone https://github.com/YOUR_USERNAME/Project_Sigmav2.git
cd Project_Sigmav2

# Configure with CMake
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2019_64"

# Build
cmake --build . --config Release

# Run
./Release/Project_Sigmav2.exe
```

### Download pre-built binary

Check [Releases](https://github.com/YOUR_USERNAME/Project_Sigmav2/releases) page for latest version.

## 📖 How to Use

### First Launch
1. Launch `Project_Sigmav2.exe`
2. Enter your license key
3. Check "Remember Me" for future sessions
4. Click "AUTHENTICATE"

### Creating a Macro (Classic Mode)
1. Set Y-Axis and X-Axis values
2. Configure shots count and delay
3. Click "ADD STEP" to add to sequence
4. Repeat to build multi-step macro
5. Click "SAVE" to export as Lua file

### Recording a Macro (Record Mode)
1. Click "RECORD MODE" button
2. Press F5 (or your custom hotkey)
3. Hold LMB (or LMB+RMB) and move mouse
4. Release to stop recording
5. Adjust points on the graph if needed
6. Click "SAVE TO FILE" to export

### Editing a Pattern
- **Zoom**: Mouse wheel
- **Pan**: Middle mouse button drag
- **Move point**: Left click + drag
- **Delete point**: Right click on point
- **Insert point**: Right click on line
- **Undo**: Ctrl+Z

### Running a Macro
- Double-click macro in library
- Or press its bound hotkey
- Hold activation button (configurable in settings)
- Watch progress bar for status

## ⚙️ Configuration

Settings are saved in `config.ini` in the application directory:

```ini
[Settings]
showOverlay=true
rmb=true
hum=false
theme=Classic
lang=English
```

## 🗂️ Project Structure

```
Project_Sigmav2/
├── CMakeLists.txt          # Build configuration
├── main.cpp                # Application entry point
├── mainwindow.cpp/h        # Main UI logic
├── crosshairoverlay.h      # Transparent overlay widget
├── dxgicapturer.h          # DXGI screen capture (WIP)
├── resources.qrc           # Qt resources
├── appicon.rc              # Windows icon
├── assets/                 # Images, fonts, backgrounds
│   ├── backgrounds/
│   └── fonts/
├── external/               # Third-party libraries
│   └── QHotkey/           # Global hotkey library
└── opencv/                 # OpenCV dependency
```

## 🐛 Known Issues

- High CPU usage during recording mode
- Occasional crash on application exit
- DXGI capture not yet implemented (placeholder only)

## 🔧 Troubleshooting

| Problem | Solution |
|---------|----------|
| "Qt6 not found" | Set `CMAKE_PREFIX_PATH` to Qt installation path |
| Hotkeys not working | Run as administrator |
| Overlay not showing | Check "Show Overlay" in settings |
| Macro not executing | Verify LMB/RMB requirement in settings |
| Recording lag | Lower recording sensitivity |

## 📝 License

This project is licensed under the MIT License - see [LICENSE](LICENSE) file for details.

## 🤝 Contributing

1. Fork the repository
2. Create feature branch (`git checkout -b feature/amazing-feature`)
3. Commit changes (`git commit -m 'Add amazing feature'`)
4. Push to branch (`git push origin feature/amazing-feature`)
5. Open Pull Request

## 📧 Contact

- **Developer**: [MacMellon6651]
- **Email**: konojornojovanna21@gmail.com
- **GitHub**: [@MacMellon6651](https://github.com/MacMellon6651)

## 🙏 Acknowledgments

- [Qt Framework](https://www.qt.io/) - Cross-platform UI
- [QHotkey](https://github.com/Skycoder42/QHotkey) - Global hotkey library
- [OpenCV](https://opencv.org/) - Computer vision library

---

<div align="center">
Made with ❤️ for Windows automation
</div>
```


### LICENSE
```markdown
MIT License

Copyright (c) 2024 [MacMellon6651]

Permission is hereby granted...
```
