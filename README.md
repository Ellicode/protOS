<center>

# protOS

[`DOCUMENTATION`](docs/INDEX.md)
&bull;
[`CONTRIBUTING`](CONTRIBUTING.md)
&bull;
[`TODO`](TODO.md)

</center>

ProtOS is an x86-64 unix-like and POSIX compliant operating system made by Boki (also known as Ellicode) for educational and learning purposes.

> [!CAUTION]
> **protOS is experimental software and is not intended for production use**. It may contain bugs, security vulnerabilities, and data-loss issues. Do not use protOS to store sensitive, personal, or confidential information. Use it at your own risk.

## Gallery

![An image showing the logs of the protOS operating system](docs/assets/readme_screnshot.png)

## History and previous versions

It all started when I wanted to learn C and had the not-so-brilliant idea to make an operating system right away... In short, it went miserably. The first version was an awful vibe-coded kernel, and the second was a slightly better and less AI-Generated piece of unstable and non-compliant software. This is now the third and hopefully the final version of this operating system journey.

## Building

First, install the required Limine dependencies using the built-in scaffolding script

```sh
./scripts/scaffold.sh
```

Since my build system of choice is CMake, compiling the kernel is actually pretty simple. Here are the commands below:

```sh
cmake -S . -B build
cmake --build build
```

> [!NOTE]
> If you are compiling on another architecture than x86-64, you'll need to **cross-compile** the kernel. Add the `--toolchain ./toolchain/x86_64.cmake` flag after the first command.

To run the kernel in QEMU, execute the command below:

```sh
./scripts/run.sh
```

## License

This project is under the GNU General Public License, version 2. Please take a look at [LICENSE](LICENSE) for more info.

---

<center>

```

⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⣰⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢀⠞⢸⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⡰⠋⠀⢸⠀⠀⠀⠀⠀⠀⢀⡄⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⡠⠊⠀⢠⡇⢸⠀⠀⢀⣠⢴⢊⢳⠁⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠀⠀⠀⠀⠀⡠⠊⠀⠀⠠⢣⠃⢸⡔⡎⡅⠀⠀⢸⠃⠀⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠀⠀⠀⢀⠎⠀⠀⠀⢠⢃⠎⢠⢇⡇⢃⢱⢰⢰⠃⠀⠀⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠀⡰⡄⡎⠀⠀⠀⠀⣨⠟⠉⠉⣉⣾⣾⠘⡼⠃⠀⠀⠀⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠀⡇⠘⠁⠀⠀⠀⡜⠁⠀⢀⠞⢡⠚⡜⢍⠀⠀⠀⠀⣀⠀⠀⠀⠀⠀⠀
⠀⠀⢀⡠⠄⣤⠤⠄⠀⢸⢁⣀⢀⠎⠀⣨⣍⡁⠈⠢⡀⠀⠀⢿⣀⢠⡀⣤⢀⢤
⠀⠀⠀⢑⡢⡤⢗⠏⡡⠋⠁⠀⢹⠀⢾⣿⣿⣷⡄⠀⠈⠢⣀⠈⠚⠙⠃⠑⢸⠁
⠀⡠⠔⠱⣎⠀⠈⢆⡇⠀⠀⠀⠀⡇⠳⢆⠉⠉⠁⠀⠦⠄⡰⠁⠀⠀⠀⠀⠀⠀
⠈⠑⣢⠀⠈⠓⠄⣈⣙⠢⠄⠤⠚⠤⢀⣈⠀⠉⠳⠤⢄⠜⠁⠀⠀⠀⠀⠀⠀⠀
⠀⠻⢄⡀⠀⠀⠀⠀⠸⡠⠐⠊⠉⠉⠀⠰⣉⣉⡍⠉⠁⠀⠀⠀⠀⠀⠀⠀⠀⠀
⠀⠀⠀⢨⠝⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠤⢜⡀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠓⢲⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢀⣀⣉⣆⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠀⠛⠁⠉⠒⠢⢄⣀⠀⠀⠀⠀⠀⠀⠱⡀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠉⠒⠠⢄⡀⢳⠒⠃⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠈⠒⠇⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
```

</center>
