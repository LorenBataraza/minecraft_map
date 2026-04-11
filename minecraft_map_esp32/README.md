# 🗺️ Minecraft Map Generator - ESP32-S3

Genera mapas estilo Minecraft directamente en tu ESP32-S3-Touch-LCD-4 de Waveshare.

## 📋 Requisitos

### Hardware
- Waveshare ESP32-S3-Touch-LCD-4 (480×480, ST7701, 8MB PSRAM)
- Cable USB-C
- Red WiFi 2.4GHz

### Software
- VSCode + PlatformIO Extension
- O: ESP-IDF v5.1+ standalone

## 🚀 Instalación

### 1. Clonar/Copiar el proyecto

```bash
cd tu-directorio-de-proyectos
# Copiar la carpeta minecraft_map_esp32
```

### 2. Descargar LodePNG

```bash
cd components/lodepng
curl -L https://raw.githubusercontent.com/lvandeve/lodepng/master/lodepng.h -o include/lodepng.h
curl -L https://raw.githubusercontent.com/lvandeve/lodepng/master/lodepng.cpp -o lodepng.c
```

### 3. Configurar WiFi

Editar `include/board_config.h`:

```c
#define WIFI_SSID     "TU_RED_WIFI"
#define WIFI_PASSWORD "TU_PASSWORD"
```

O usar build flags en `platformio.ini`:

```ini
build_flags = 
    -DWIFI_SSID=\"MiRed\"
    -DWIFI_PASSWORD=\"MiPassword\"
```

### 4. Configurar ubicación inicial

En `include/board_config.h`:

```c
#define DEFAULT_LAT   -34.6037f   // Buenos Aires
#define DEFAULT_LON   -58.3816f
#define DEFAULT_ZOOM  14
```

### 5. Compilar y flashear

#### Con PlatformIO:
```bash
pio run -t upload
pio device monitor
```

#### Con ESP-IDF:
```bash
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

## 📁 Estructura del Proyecto

```
minecraft_map_esp32/
├── platformio.ini          # Configuración PlatformIO
├── sdkconfig.defaults      # Configuración ESP-IDF (PSRAM, WiFi, etc.)
├── partitions.csv          # Particiones de flash
├── CMakeLists.txt          # Build principal
│
├── include/
│   └── board_config.h      # Pines, WiFi, configuración
│
├── src/
│   └── main.c              # Entry point y pipeline principal
│
└── components/
    ├── wifi_manager/       # Conexión WiFi
    ├── lcd_driver/         # Driver ST7701 + TCA9554
    ├── tile_fetcher/       # HTTP client + PNG decoder
    ├── minecraft_processor/# Pixelizer + paleta + renderizado
    └── lodepng/            # Decodificador PNG (descargar)
```

## 🔧 Pipeline de Procesamiento

```
1. WiFi Connect
       ↓
2. Calculate tile coordinates (lat/lon → x,y,zoom)
       ↓
3. Download 2×2 tiles from OpenTopoMap (HTTP)
       ↓
4. Decode PNG → RGB888 buffer (lodepng)
       ↓
5. Pixelize (8×8 blocks → average color)
       ↓
6. Apply Minecraft palette (36 colors)
       ↓
7. Crop center 480×480, convert RGB888→RGB565
       ↓
8. Draw border + pointer
       ↓
9. DMA to LCD via RGB interface
```

## 🗺️ Niveles de Zoom

| Zoom | Metros visibles | Uso típico |
|------|-----------------|------------|
| 11   | ~20 km          | Ciudad/región |
| 14   | ~2 km           | Barrio (default) |
| 17   | ~200 m          | Manzana/edificio |

## 📝 Notas Técnicas

### Memoria
- Framebuffer: ~450 KB (PSRAM)
- Work buffer: ~768 KB (PSRAM)
- HTTP buffer: ~32 KB (PSRAM)
- Palette LUT: ~32 KB (SRAM)

### LCD
- Driver: ST7701 (RGB interface, no SPI frame transfer)
- IO Expander: TCA9554 (I2C, controla reset/backlight/CS)
- Refresh: DMA automático desde framebuffer en PSRAM

### Tile Server
- OpenTopoMap (HTTP port 80, sin HTTPS)
- Rate limiting: 100ms entre requests
- User-Agent requerido

## 🐛 Troubleshooting

### LCD no enciende
1. Verificar alimentación (5V suficiente)
2. Verificar I2C del TCA9554 (pines 8/9)
3. Revisar secuencia de init del ST7701

### WiFi no conecta
1. Solo 2.4GHz soportado
2. Verificar SSID/password
3. Revisar logs por serial

### Tiles no cargan
1. Verificar conexión WiFi
2. Probar URL manualmente: `http://tile.opentopomap.org/14/5234/9123.png`
3. El servidor puede tener rate limiting

### Colores incorrectos
1. Verificar orden de bits RGB vs BGR
2. El ST7701 usa RGB, no BGR

## 📜 Licencia

MIT License

## 🙏 Créditos

- OpenStreetMap contributors (map data)
- OpenTopoMap (tile rendering)
- LodePNG by Lode Vandevenne
- Waveshare (hardware)
