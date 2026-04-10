#!/usr/bin/env python3
"""
Script runner para el generador de mapas estilo Minecraft.
Configura el entorno correctamente antes de ejecutar.
"""

import sys
import os
from pathlib import Path

# Configurar el path correctamente
script_dir = Path(__file__).parent.absolute()
sys.path.insert(0, str(script_dir))
os.chdir(script_dir)

# Ahora importar todo con imports absolutos
import argparse
from typing import Tuple
from PIL import Image
import numpy as np
import requests
import io
import time
import math
from dataclasses import dataclass
from enum import Enum
from typing import List

# ============================================================================
# CONFIGURACIÓN
# ============================================================================

class MinecraftColor(Enum):
    GRASS = (127, 178, 56)
    SAND = (247, 233, 163)
    WOOL = (199, 199, 199)
    FIRE = (255, 0, 0)
    ICE = (160, 160, 255)
    METAL = (167, 167, 167)
    PLANT = (0, 124, 0)
    SNOW = (255, 255, 255)
    CLAY = (164, 168, 184)
    DIRT = (151, 109, 77)
    STONE = (112, 112, 112)
    WATER = (64, 64, 255)
    WOOD = (143, 119, 72)
    QUARTZ = (255, 252, 245)
    ORANGE = (216, 127, 51)
    MAGENTA = (178, 76, 216)
    LIGHT_BLUE = (102, 153, 216)
    YELLOW = (229, 229, 51)
    LIME = (127, 204, 25)
    PINK = (242, 127, 165)
    GRAY = (76, 76, 76)
    LIGHT_GRAY = (153, 153, 153)
    CYAN = (76, 127, 153)
    PURPLE = (127, 63, 178)
    BLUE = (51, 76, 178)
    BROWN = (102, 76, 51)
    GREEN = (102, 127, 51)
    RED = (153, 51, 51)
    BLACK = (25, 25, 25)
    GOLD = (250, 238, 77)
    DIAMOND = (92, 219, 213)
    LAPIS = (74, 128, 255)
    EMERALD = (0, 217, 58)
    PODZOL = (129, 86, 49)
    NETHER = (112, 2, 0)
    TERRACOTTA = (209, 177, 161)


def get_minecraft_palette() -> List[Tuple[int, int, int]]:
    return [color.value for color in MinecraftColor]


@dataclass
class ZoomLevel:
    name: str
    meters_visible: int
    pixels_per_block: int
    osm_zoom: int


ZOOM_LEVELS = {
    "close": ZoomLevel("Cercano", 200, 16, 17),
    "medium": ZoomLevel("Medio", 2000, 8, 14),
    "far": ZoomLevel("Lejano", 20000, 4, 11),
}

MAP_PROVIDERS = {
    "openstreetmap_topo": {
        "url": "https://tile.opentopomap.org/{z}/{x}/{y}.png",
        "name": "OpenTopoMap",
    },
    "openstreetmap": {
        "url": "https://tile.openstreetmap.org/{z}/{x}/{y}.png",
        "name": "OpenStreetMap",
    },
}


# ============================================================================
# PROVEEDOR DE TILES
# ============================================================================

class TileProvider:
    def __init__(self, provider: str = "openstreetmap_topo"):
        config = MAP_PROVIDERS.get(provider, MAP_PROVIDERS["openstreetmap_topo"])
        self.tile_url = config["url"]
        self.tile_size = 256
        self.headers = {"User-Agent": "MinecraftMapGenerator/1.0"}
        self.cache = {}
    
    def lat_lon_to_tile(self, lat: float, lon: float, zoom: int) -> Tuple[int, int]:
        n = 2 ** zoom
        x = int((lon + 180.0) / 360.0 * n)
        lat_rad = math.radians(lat)
        y = int((1.0 - math.asinh(math.tan(lat_rad)) / math.pi) / 2.0 * n)
        return x, y
    
    def get_tile(self, x: int, y: int, zoom: int) -> Image.Image:
        cache_key = (x, y, zoom)
        if cache_key in self.cache:
            return self.cache[cache_key].copy()
        
        url = self.tile_url.format(z=zoom, x=x, y=y)
        
        try:
            time.sleep(0.1)  # Rate limiting
            response = requests.get(url, headers=self.headers, timeout=30)
            response.raise_for_status()
            image = Image.open(io.BytesIO(response.content)).convert("RGB")
            self.cache[cache_key] = image.copy()
            return image
        except Exception as e:
            print(f"  Error descargando tile: {e}")
            return Image.new("RGB", (256, 256), (128, 128, 128))
    
    def get_map(self, lat: float, lon: float, zoom: int, width: int, height: int) -> Image.Image:
        center_x, center_y = self.lat_lon_to_tile(lat, lon, zoom)
        
        tiles_x = (width // self.tile_size) + 3
        tiles_y = (height // self.tile_size) + 3
        
        if tiles_x % 2 == 0: tiles_x += 1
        if tiles_y % 2 == 0: tiles_y += 1
        
        half_w = tiles_x // 2
        half_h = tiles_y // 2
        
        total_w = tiles_x * self.tile_size
        total_h = tiles_y * self.tile_size
        result = Image.new("RGB", (total_w, total_h))
        
        for ty in range(tiles_y):
            for tx in range(tiles_x):
                tile_x = center_x - half_w + tx
                tile_y = center_y - half_h + ty
                tile = self.get_tile(tile_x, tile_y, zoom)
                result.paste(tile, (tx * self.tile_size, ty * self.tile_size))
        
        # Recortar al tamaño deseado
        offset_x = (total_w - width) // 2
        offset_y = (total_h - height) // 2
        return result.crop((offset_x, offset_y, offset_x + width, offset_y + height))


# ============================================================================
# PROCESADORES
# ============================================================================

class Pixelizer:
    def __init__(self, block_size: int = 8):
        self.block_size = block_size
    
    def pixelize(self, image: Image.Image, output_block_size: int = None) -> Image.Image:
        if image.mode != "RGB":
            image = image.convert("RGB")
        
        img_array = np.array(image)
        height, width = img_array.shape[:2]
        
        blocks_x = width // self.block_size
        blocks_y = height // self.block_size
        
        block_colors = np.zeros((blocks_y, blocks_x, 3), dtype=np.uint8)
        
        for by in range(blocks_y):
            for bx in range(blocks_x):
                y_start = by * self.block_size
                y_end = y_start + self.block_size
                x_start = bx * self.block_size
                x_end = x_start + self.block_size
                
                block = img_array[y_start:y_end, x_start:x_end]
                block_colors[by, bx] = np.mean(block.reshape(-1, 3), axis=0).astype(np.uint8)
        
        out_block = output_block_size or self.block_size
        out_width = blocks_x * out_block
        out_height = blocks_y * out_block
        
        result = np.zeros((out_height, out_width, 3), dtype=np.uint8)
        
        for by in range(blocks_y):
            for bx in range(blocks_x):
                y_start = by * out_block
                y_end = y_start + out_block
                x_start = bx * out_block
                x_end = x_start + out_block
                result[y_start:y_end, x_start:x_end] = block_colors[by, bx]
        
        return Image.fromarray(result, mode="RGB")


class PaletteMapper:
    def __init__(self):
        self.palette = get_minecraft_palette()
        self._palette_array = np.array(self.palette, dtype=np.float32)
        self._build_lut()
    
    def _build_lut(self):
        levels = 32
        self.lut = np.zeros((levels, levels, levels, 3), dtype=np.uint8)
        
        for r in range(levels):
            for g in range(levels):
                for b in range(levels):
                    color = np.array([
                        r * 255 // (levels - 1),
                        g * 255 // (levels - 1),
                        b * 255 // (levels - 1)
                    ], dtype=np.float32)
                    
                    distances = np.sqrt(np.sum((self._palette_array - color) ** 2, axis=1))
                    nearest_idx = np.argmin(distances)
                    self.lut[r, g, b] = self.palette[nearest_idx]
    
    def map_image(self, image: Image.Image) -> Image.Image:
        if image.mode != "RGB":
            image = image.convert("RGB")
        
        img_array = np.array(image)
        shift = 3  # 8 - 5 bits = 3
        
        r_idx = img_array[:, :, 0] >> shift
        g_idx = img_array[:, :, 1] >> shift
        b_idx = img_array[:, :, 2] >> shift
        
        result = self.lut[r_idx, g_idx, b_idx]
        return Image.fromarray(result, mode="RGB")


# ============================================================================
# RENDERIZADOR
# ============================================================================

class MinecraftRenderer:
    def __init__(self, pointer_size: int = 24):
        self.pointer_size = pointer_size
        self._create_pointer()
    
    def _create_pointer(self):
        size = self.pointer_size
        canvas_size = size * 2
        
        self.pointer = Image.new("RGBA", (canvas_size, canvas_size), (0, 0, 0, 0))
        
        from PIL import ImageDraw
        draw = ImageDraw.Draw(self.pointer)
        
        oval_width = int(size * 0.8)
        oval_height = int(size * 1.2)
        
        center_x = canvas_size // 2
        center_y = canvas_size // 2
        
        outer_left = center_x - oval_width // 2
        outer_top = center_y - oval_height // 2
        outer_right = center_x + oval_width // 2
        outer_bottom = center_y + oval_height // 2
        
        # Sombra
        shadow_offset = max(2, size // 8)
        draw.ellipse(
            [outer_left + shadow_offset, outer_top + shadow_offset,
             outer_right + shadow_offset, outer_bottom + shadow_offset],
            fill=(60, 60, 60, 128)
        )
        
        # Borde negro
        draw.ellipse([outer_left, outer_top, outer_right, outer_bottom], fill=(0, 0, 0, 255))
        
        # Relleno blanco
        border_thickness = max(2, size // 6)
        draw.ellipse(
            [outer_left + border_thickness, outer_top + border_thickness,
             outer_right - border_thickness, outer_bottom - border_thickness],
            fill=(255, 255, 255, 255)
        )
    
    def render(self, map_image: Image.Image, show_pointer: bool = True) -> Image.Image:
        if map_image.mode != "RGBA":
            result = map_image.convert("RGBA")
        else:
            result = map_image.copy()
        
        # Agregar borde
        width, height = result.size
        border_width = 4
        border_color = (139, 119, 101)
        
        new_width = width + 2 * border_width
        new_height = height + 2 * border_width
        
        bordered = Image.new("RGBA", (new_width, new_height), (*border_color, 255))
        bordered.paste(result, (border_width, border_width))
        result = bordered
        
        # Agregar puntero
        if show_pointer:
            width, height = result.size
            px = width // 2
            py = height // 2
            
            pointer_w, pointer_h = self.pointer.size
            paste_x = px - pointer_w // 2
            paste_y = py - pointer_h // 2
            
            result.paste(self.pointer, (paste_x, paste_y), self.pointer)
        
        return result


# ============================================================================
# GENERADOR PRINCIPAL
# ============================================================================

class MinecraftMapGenerator:
    def __init__(self, provider: str = "openstreetmap_topo", block_size: int = 8):
        self.provider = TileProvider(provider)
        self.pixelizer = Pixelizer(block_size)
        self.palette_mapper = PaletteMapper()
        self.renderer = MinecraftRenderer()
    
    def generate(
        self,
        latitude: float,
        longitude: float,
        zoom: str = "medium",
        width: int = 512,
        height: int = 512,
        show_pointer: bool = True
    ) -> Image.Image:
        
        if zoom not in ZOOM_LEVELS:
            raise ValueError(f"Zoom '{zoom}' no válido")
        
        zoom_config = ZOOM_LEVELS[zoom]
        
        print(f"Generando mapa estilo Minecraft...")
        print(f"  Ubicación: ({latitude}, {longitude})")
        print(f"  Zoom: {zoom_config.name} ({zoom_config.meters_visible}m visibles)")
        print(f"  Tamaño: {width}x{height}px")
        
        print("  [1/4] Descargando tiles...")
        raw_map = self.provider.get_map(latitude, longitude, zoom_config.osm_zoom, width, height)
        
        print("  [2/4] Pixelizando...")
        pixelized = self.pixelizer.pixelize(raw_map, zoom_config.pixels_per_block)
        
        print("  [3/4] Aplicando paleta de Minecraft...")
        minecraft_colored = self.palette_mapper.map_image(pixelized)
        
        print("  [4/4] Renderizando estilo final...")
        final_map = self.renderer.render(minecraft_colored, show_pointer)
        
        print("¡Mapa generado!")
        return final_map
    
    def generate_and_save(self, latitude: float, longitude: float, output_path: str, **kwargs) -> str:
        map_image = self.generate(latitude, longitude, **kwargs)
        
        if map_image.mode == "RGBA":
            background = Image.new("RGB", map_image.size, (255, 255, 255))
            background.paste(map_image, mask=map_image.split()[3])
            map_image = background
        
        output = Path(output_path)
        map_image.save(output, format="PNG")
        
        print(f"Mapa guardado en: {output.absolute()}")
        return str(output.absolute())


# ============================================================================
# CLI
# ============================================================================

def main():
    parser = argparse.ArgumentParser(
        description="Genera mapas estilo Minecraft desde OpenStreetMap"
    )
    
    parser.add_argument("--lat", type=float, required=True, help="Latitud")
    parser.add_argument("--lon", type=float, required=True, help="Longitud")
    parser.add_argument("--zoom", type=str, default="medium", choices=["close", "medium", "far"])
    parser.add_argument("--output", "-o", type=str, default="minecraft_map.png")
    parser.add_argument("--width", type=int, default=512)
    parser.add_argument("--height", type=int, default=512)
    parser.add_argument("--provider", type=str, default="openstreetmap_topo")
    parser.add_argument("--no-pointer", action="store_true")
    parser.add_argument("--block-size", type=int, default=8)
    
    args = parser.parse_args()
    
    generator = MinecraftMapGenerator(provider=args.provider, block_size=args.block_size)
    
    generator.generate_and_save(
        latitude=args.lat,
        longitude=args.lon,
        output_path=args.output,
        zoom=args.zoom,
        width=args.width,
        height=args.height,
        show_pointer=not args.no_pointer
    )


if __name__ == "__main__":
    main()
