# gtrain

Escena ferroviaria ASCII en **C puro** con **TrueColor (24-bit)** y paleta **Gruvbox Material** (`#282828`), sin dependencias externas ni flags.

![gtrain](assets/preview.png)

## Compilar e instalar

```bash
make
make install   # instala en ~/.local/bin/gtrain
```

## Uso

```bash
gtrain
```

Incluye 2 vías (una por sentido), cielo estrellado colorido con estrellas fugaces, luna, nubes, montañas, pinos, postes de señalización y 3 tipos de trenes completos: **vapor** (con humo animado), **carga** (contenedores y cisternas de colores) y **expreso moderno**.

## Controles en vivo

- `s`: silbato visual (destello de faros y ráfaga de vapor)
- `Space` / `p`: pausar / reanudar
- `r`: regenerar trenes y cielo
- `q` / `Esc` / `Ctrl+C`: salir
