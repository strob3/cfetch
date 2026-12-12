# cfetch

A lightweight and ultra-fast, bare-bones system info fetch tool made with **C** for Linux that executes in practically 0s. 

![Preview](assets/demo.png)

## Installation

### Option 1: Direct binary download (any x86_64 Linux)

```bash
sudo curl -fsSL https://github.com/strob3/cfetch/releases/latest/download/cfetch-linux-x86_64 -o /usr/local/bin/cfetch && sudo chmod +x /usr/local/bin/cfetch
```
> This command will fetch the latest release from [Releases](https://github.com/strob3/cfetch/releases/latest), install it to /usr/local/bin/cfetch and make it executable.

### Option 2: Build from source

Requires GCC 15+, GNU Make, and SQLite dev headers.

```bash
# Fedora
sudo dnf install gcc make sqlite-devel

# Ubuntu / Debian
sudo apt install gcc-15 make libsqlite3-dev

# Arch 
sudo pacman -S gcc make sqlite
```

Then, compile and install:

```bash
git clone https://github.com/strob3/cfetch.git
cd cfetch
make
sudo make install
```

## Config

Create `~/.config/cfetch/config` and use the config template below to declare which modules to include/omit:

```ini
# available:
# title, separator, os, os_age, kernel, packages, uptime,
# shell, terminal, wm, cpu, memory, disk, break, colors

modules = title, separator, os, os_age, kernel, packages, uptime, shell, terminal, wm, cpu, memory, disk, break, colors

# ansi color code (31=red, 32=green, 33=yellow, 34=blue, 35=magenta, 36=cyan, 37=white)
accent_color = 36
```

### Changing the logo

Edit `logo.txt` in the repository root with your own ascii or unicode block art and rebuild with `make` to embed it into the binary.

## License

[MIT](LICENSE)

