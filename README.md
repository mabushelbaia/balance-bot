# Balance Bot Bootcamp

A step-by-step guide to building a two-wheel self-balancing robot on the TI EK-TM4C123GXL LaunchPad, with every
driver written at register level (CMSIS headers, arm-none-eabi-gcc, no vendor library). It's my own build
log, shared as a bootcamp: not an official course.

Site: https://balance.birzeit.me

## Write locally

```bash
npm install
npm run dev        # http://localhost:5173
npm run build      # the published site, in .vitepress/dist
```

| Path | What goes there |
| --- | --- |
| `modules/modN-short-name.md` | One page per module; `N` orders them |
| `modules/index.md` | The Bootcamp Map (its table is generated) |
| `setup/<page>.md` | Getting Started pages; `order:` sets their place |
| `snippets/` | Compile-checked code included into pages with `<<< @/snippets/...` |
| `lab.config.mts` | Name, colour, planned modules, sidebar links |

Built from the ECE-Birzeit lab-template. Text under CC BY 4.0 (`LICENSE`), code under MIT (`LICENSE-CODE`).
