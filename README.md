# 🗺️ Minecraft Map Generator

Genera mapas estilo Minecraft a partir de datos de OpenStreetMap.

## Estructura del Proyecto

```
minecraft_map/
├── run.py                  # Script principal (todo-en-uno)
├── main.py                 # Versión modular
├── config.py               # Configuración y paleta de colores
├── providers/
│   ├── base.py             # Interfaz abstracta
│   └── openstreetmap.py    # Proveedor OSM
├── processors/
│   ├── pixelizer.py        # Pixelización de imágenes
│   └── palette_mapper.py   # Mapeo a paleta MC
└── renderers/
    └── minecraft_style.py  # Renderizado final + puntero
```

## Instalación

```bash
pip install pillow numpy requests
```

## Uso Básico

### Línea de Comandos

```bash
# Mapa de Buenos Aires (zoom medio)
python run.py --lat -34.6037 --lon -58.3816 --zoom medium --output mi_mapa.png

# Mapa cercano (200m visibles)
python run.py --lat -34.6083 --lon -58.3712 --zoom close --output plaza_mayo.png

# Mapa lejano (20km visibles)
python run.py --lat -34.6037 --lon -58.3816 --zoom far --output buenos_aires.png
```

### Como Módulo Python

```python
from minecraft_map.run import MinecraftMapGenerator

generator = MinecraftMapGenerator(
    provider="openstreetmap_topo",  # o "openstreetmap"
    block_size=8
)

# Generar mapa
map_image = generator.generate(
    latitude=-34.6037,
    longitude=-58.3816,
    zoom="medium",      # "close", "medium", "far"
    width=512,
    height=512,
    show_pointer=True
)

# Guardar
map_image.save("mi_mapa.png")
```

## Parámetros

| Parámetro | Descripción | Valores |
|-----------|-------------|---------|
| `--lat` | Latitud del centro | Número decimal |
| `--lon` | Longitud del centro | Número decimal |
| `--zoom` | Nivel de zoom | `close` (200m), `medium` (2km), `far` (20km) |
| `--output` | Archivo de salida | Ruta del PNG |
| `--width` | Ancho en píxeles | Default: 512 |
| `--height` | Alto en píxeles | Default: 512 |
| `--provider` | Proveedor de tiles | `openstreetmap_topo`, `openstreetmap` |
| `--no-pointer` | Ocultar puntero | Flag |
| `--block-size` | Tamaño de bloque | Default: 8 |

## Proveedores Disponibles

| Proveedor | Descripción |
|-----------|-------------|
| `openstreetmap_topo` | Mapa topográfico (por defecto) |
| `openstreetmap` | Mapa estándar |

## Para Cambiar a Google Maps

Editar `config.py` y usar:
- `google_terrain` - Vista terreno
- `google_satellite` - Vista satelital
- `google_roadmap` - Vista de calles

⚠️ Google Maps requiere API key para uso intensivo.

## Paleta de Colores

El generador usa la paleta oficial del mapa de Minecraft vanilla con 36 colores base:

- 🟢 Grass, Plant, Lime, Green
- 🟤 Dirt, Wood, Podzol, Brown
- 🔵 Water, Ice, Lapis, Diamond
- ⚪ Snow, Wool, Quartz
- ⚫ Stone, Metal, Gray, Black
- 🟡 Sand, Gold, Yellow
- 🔴 Fire, Red, Nether
- Y más...

## Versión Web (React)

También se incluye `MinecraftMapGenerator.jsx` - una versión web interactiva que funciona directamente en el navegador.

## Licencia

MIT License
