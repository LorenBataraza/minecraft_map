import React, { useState, useRef, useEffect, useCallback } from 'react';

// ============================================================================
// PALETA DE COLORES DE MINECRAFT
// ============================================================================
const MINECRAFT_PALETTE = [
  [127, 178, 56],   // GRASS
  [247, 233, 163],  // SAND
  [199, 199, 199],  // WOOL
  [255, 0, 0],      // FIRE
  [160, 160, 255],  // ICE
  [167, 167, 167],  // METAL
  [0, 124, 0],      // PLANT
  [255, 255, 255],  // SNOW
  [164, 168, 184],  // CLAY
  [151, 109, 77],   // DIRT
  [112, 112, 112],  // STONE
  [64, 64, 255],    // WATER
  [143, 119, 72],   // WOOD
  [255, 252, 245],  // QUARTZ
  [216, 127, 51],   // ORANGE
  [178, 76, 216],   // MAGENTA
  [102, 153, 216],  // LIGHT_BLUE
  [229, 229, 51],   // YELLOW
  [127, 204, 25],   // LIME
  [242, 127, 165],  // PINK
  [76, 76, 76],     // GRAY
  [153, 153, 153],  // LIGHT_GRAY
  [76, 127, 153],   // CYAN
  [127, 63, 178],   // PURPLE
  [51, 76, 178],    // BLUE
  [102, 76, 51],    // BROWN
  [102, 127, 51],   // GREEN
  [153, 51, 51],    // RED
  [25, 25, 25],     // BLACK
  [250, 238, 77],   // GOLD
  [92, 219, 213],   // DIAMOND
  [74, 128, 255],   // LAPIS
  [0, 217, 58],     // EMERALD
  [129, 86, 49],    // PODZOL
  [112, 2, 0],      // NETHER
  [209, 177, 161],  // TERRACOTTA
];

// ============================================================================
// ZOOM LEVELS
// ============================================================================
const ZOOM_LEVELS = {
  close: { name: 'Cercano', meters: 200, blockSize: 16, osmZoom: 17 },
  medium: { name: 'Medio', meters: 2000, blockSize: 8, osmZoom: 14 },
  far: { name: 'Lejano', meters: 20000, blockSize: 4, osmZoom: 11 },
};

const MAP_PROVIDERS = {
  openstreetmap_topo: {
    name: 'OpenTopoMap',
    url: 'https://tile.opentopomap.org/{z}/{x}/{y}.png',
  },
  openstreetmap: {
    name: 'OpenStreetMap',
    url: 'https://tile.openstreetmap.org/{z}/{x}/{y}.png',
  },
};

// ============================================================================
// UTILIDADES
// ============================================================================
const latLonToTile = (lat, lon, zoom) => {
  const n = Math.pow(2, zoom);
  const x = Math.floor((lon + 180) / 360 * n);
  const latRad = lat * Math.PI / 180;
  const y = Math.floor((1 - Math.asinh(Math.tan(latRad)) / Math.PI) / 2 * n);
  return { x, y };
};

const findNearestColor = (r, g, b) => {
  let minDist = Infinity;
  let nearest = MINECRAFT_PALETTE[0];
  
  for (const color of MINECRAFT_PALETTE) {
    const dist = Math.sqrt(
      Math.pow(r - color[0], 2) +
      Math.pow(g - color[1], 2) +
      Math.pow(b - color[2], 2)
    );
    if (dist < minDist) {
      minDist = dist;
      nearest = color;
    }
  }
  return nearest;
};

// ============================================================================
// COMPONENTE DEL PUNTERO
// ============================================================================
const MinecraftPointer = ({ x, y, size = 24 }) => {
  const ovalWidth = size * 0.8;
  const ovalHeight = size * 1.2;
  
  return (
    <g transform={`translate(${x}, ${y})`}>
      {/* Sombra */}
      <ellipse
        cx={3}
        cy={3}
        rx={ovalWidth / 2}
        ry={ovalHeight / 2}
        fill="rgba(60, 60, 60, 0.5)"
      />
      {/* Borde negro */}
      <ellipse
        cx={0}
        cy={0}
        rx={ovalWidth / 2}
        ry={ovalHeight / 2}
        fill="#000"
      />
      {/* Relleno blanco */}
      <ellipse
        cx={0}
        cy={0}
        rx={ovalWidth / 2 - 3}
        ry={ovalHeight / 2 - 3}
        fill="#fff"
      />
      {/* Highlight */}
      <ellipse
        cx={-ovalWidth / 6}
        cy={-ovalHeight / 6}
        rx={3}
        ry={3}
        fill="rgba(255, 255, 255, 0.7)"
      />
    </g>
  );
};

// ============================================================================
// COMPONENTE PRINCIPAL
// ============================================================================
export default function MinecraftMapGenerator() {
  const [lat, setLat] = useState(-34.6037);
  const [lon, setLon] = useState(-58.3816);
  const [zoom, setZoom] = useState('medium');
  const [provider, setProvider] = useState('openstreetmap_topo');
  const [showPointer, setShowPointer] = useState(true);
  const [isGenerating, setIsGenerating] = useState(false);
  const [progress, setProgress] = useState('');
  const [mapDataUrl, setMapDataUrl] = useState(null);
  
  const canvasRef = useRef(null);
  const outputCanvasRef = useRef(null);
  
  const mapSize = 512;

  const generateMap = useCallback(async () => {
    setIsGenerating(true);
    setProgress('Inicializando...');
    
    const canvas = canvasRef.current;
    const ctx = canvas.getContext('2d');
    const outputCanvas = outputCanvasRef.current;
    const outputCtx = outputCanvas.getContext('2d');
    
    const zoomConfig = ZOOM_LEVELS[zoom];
    const providerConfig = MAP_PROVIDERS[provider];
    const tileSize = 256;
    
    // Calcular tiles necesarios
    const tilesNeeded = Math.ceil(mapSize / tileSize) + 2;
    const { x: centerX, y: centerY } = latLonToTile(lat, lon, zoomConfig.osmZoom);
    
    const halfTiles = Math.floor(tilesNeeded / 2);
    const startX = centerX - halfTiles;
    const startY = centerY - halfTiles;
    
    // Tamaño del canvas de trabajo
    const workWidth = tilesNeeded * tileSize;
    const workHeight = tilesNeeded * tileSize;
    canvas.width = workWidth;
    canvas.height = workHeight;
    
    // Descargar tiles
    setProgress('Descargando tiles del mapa...');
    
    const loadTile = (tx, ty) => {
      return new Promise((resolve) => {
        const img = new Image();
        img.crossOrigin = 'anonymous';
        img.onload = () => resolve({ img, tx, ty, success: true });
        img.onerror = () => resolve({ tx, ty, success: false });
        const url = providerConfig.url
          .replace('{z}', zoomConfig.osmZoom)
          .replace('{x}', startX + tx)
          .replace('{y}', startY + ty);
        img.src = url;
      });
    };
    
    const tilePromises = [];
    for (let ty = 0; ty < tilesNeeded; ty++) {
      for (let tx = 0; tx < tilesNeeded; tx++) {
        tilePromises.push(loadTile(tx, ty));
      }
    }
    
    const tiles = await Promise.all(tilePromises);
    
    // Dibujar tiles
    ctx.fillStyle = '#808080';
    ctx.fillRect(0, 0, workWidth, workHeight);
    
    for (const tile of tiles) {
      if (tile.success) {
        ctx.drawImage(tile.img, tile.tx * tileSize, tile.ty * tileSize);
      }
    }
    
    // Recortar al centro
    const offsetX = (workWidth - mapSize) / 2;
    const offsetY = (workHeight - mapSize) / 2;
    
    const imageData = ctx.getImageData(offsetX, offsetY, mapSize, mapSize);
    
    // Pixelizar
    setProgress('Pixelizando...');
    await new Promise(r => setTimeout(r, 50));
    
    const blockSize = zoomConfig.blockSize;
    const blocksX = Math.floor(mapSize / blockSize);
    const blocksY = Math.floor(mapSize / blockSize);
    
    outputCanvas.width = mapSize + 8;
    outputCanvas.height = mapSize + 8;
    
    // Fondo del borde
    outputCtx.fillStyle = '#8B7765';
    outputCtx.fillRect(0, 0, outputCanvas.width, outputCanvas.height);
    
    // Borde 3D
    outputCtx.fillStyle = '#A89585';
    outputCtx.fillRect(0, 0, outputCanvas.width, 2);
    outputCtx.fillRect(0, 0, 2, outputCanvas.height);
    outputCtx.fillStyle = '#6B5745';
    outputCtx.fillRect(0, outputCanvas.height - 2, outputCanvas.width, 2);
    outputCtx.fillRect(outputCanvas.width - 2, 0, 2, outputCanvas.height);
    
    // Aplicar paleta de Minecraft
    setProgress('Aplicando paleta de Minecraft...');
    await new Promise(r => setTimeout(r, 50));
    
    for (let by = 0; by < blocksY; by++) {
      for (let bx = 0; bx < blocksX; bx++) {
        // Calcular color promedio del bloque
        let totalR = 0, totalG = 0, totalB = 0;
        let count = 0;
        
        for (let py = 0; py < blockSize; py++) {
          for (let px = 0; px < blockSize; px++) {
            const sx = bx * blockSize + px;
            const sy = by * blockSize + py;
            const idx = (sy * mapSize + sx) * 4;
            
            totalR += imageData.data[idx];
            totalG += imageData.data[idx + 1];
            totalB += imageData.data[idx + 2];
            count++;
          }
        }
        
        const avgR = Math.round(totalR / count);
        const avgG = Math.round(totalG / count);
        const avgB = Math.round(totalB / count);
        
        // Encontrar color más cercano en la paleta
        const [r, g, b] = findNearestColor(avgR, avgG, avgB);
        
        // Dibujar bloque
        outputCtx.fillStyle = `rgb(${r}, ${g}, ${b})`;
        outputCtx.fillRect(4 + bx * blockSize, 4 + by * blockSize, blockSize, blockSize);
      }
    }
    
    // Dibujar puntero como SVG overlay
    setProgress('Finalizando...');
    
    // Guardar como data URL
    setMapDataUrl(outputCanvas.toDataURL('image/png'));
    
    setProgress('¡Completado!');
    setIsGenerating(false);
  }, [lat, lon, zoom, provider]);

  const downloadMap = () => {
    if (mapDataUrl) {
      const link = document.createElement('a');
      link.download = `minecraft_map_${lat}_${lon}_${zoom}.png`;
      link.href = mapDataUrl;
      link.click();
    }
  };

  return (
    <div style={{
      minHeight: '100vh',
      background: 'linear-gradient(135deg, #1a472a 0%, #2d5a3f 50%, #1a472a 100%)',
      fontFamily: '"Press Start 2P", "VT323", monospace',
      padding: '20px',
      color: '#fff',
    }}>
      {/* Cargar fuente pixelada */}
      <style>{`
        @import url('https://fonts.googleapis.com/css2?family=VT323&display=swap');
        
        * {
          image-rendering: pixelated;
          image-rendering: -moz-crisp-edges;
          image-rendering: crisp-edges;
        }
        
        .pixel-button {
          background: linear-gradient(180deg, #8B8B8B 0%, #5B5B5B 50%, #4B4B4B 100%);
          border: 4px solid;
          border-color: #ABABAB #3B3B3B #3B3B3B #ABABAB;
          color: #fff;
          padding: 12px 24px;
          font-family: 'VT323', monospace;
          font-size: 18px;
          cursor: pointer;
          text-shadow: 2px 2px 0 #000;
          transition: all 0.1s;
        }
        
        .pixel-button:hover {
          background: linear-gradient(180deg, #9B9B9B 0%, #6B6B6B 50%, #5B5B5B 100%);
        }
        
        .pixel-button:active {
          border-color: #3B3B3B #ABABAB #ABABAB #3B3B3B;
        }
        
        .pixel-button:disabled {
          opacity: 0.6;
          cursor: not-allowed;
        }
        
        .pixel-input {
          background: #000;
          border: 3px solid;
          border-color: #3B3B3B #ABABAB #ABABAB #3B3B3B;
          color: #0f0;
          padding: 10px 14px;
          font-family: 'VT323', monospace;
          font-size: 18px;
          width: 100%;
          box-sizing: border-box;
        }
        
        .pixel-select {
          background: #3a3a3a;
          border: 3px solid;
          border-color: #ABABAB #3B3B3B #3B3B3B #ABABAB;
          color: #fff;
          padding: 10px 14px;
          font-family: 'VT323', monospace;
          font-size: 16px;
          width: 100%;
          cursor: pointer;
        }
        
        .mc-panel {
          background: #c6c6c6;
          border: 4px solid;
          border-color: #fff #555 #555 #fff;
          padding: 16px;
          box-shadow: 4px 4px 0 rgba(0,0,0,0.3);
        }
        
        .mc-title {
          background: linear-gradient(180deg, #4a9c2d 0%, #2d6b1a 100%);
          border: 3px solid #1a4010;
          padding: 12px 24px;
          text-align: center;
          font-size: 24px;
          color: #fff;
          text-shadow: 3px 3px 0 #1a4010;
          letter-spacing: 2px;
        }
        
        .label {
          color: #404040;
          font-size: 14px;
          margin-bottom: 6px;
          text-shadow: 1px 1px 0 #fff;
        }
      `}</style>
      
      {/* Canvas ocultos para procesamiento */}
      <canvas ref={canvasRef} style={{ display: 'none' }} />
      <canvas ref={outputCanvasRef} style={{ display: 'none' }} />
      
      <div style={{ maxWidth: '900px', margin: '0 auto' }}>
        {/* Título */}
        <div className="mc-title" style={{ marginBottom: '20px' }}>
          🗺️ MINECRAFT MAP GENERATOR 🗺️
        </div>
        
        <div style={{ display: 'grid', gridTemplateColumns: '1fr 1fr', gap: '20px' }}>
          {/* Panel de controles */}
          <div className="mc-panel">
            <h3 style={{ color: '#404040', margin: '0 0 16px 0', fontSize: '16px', textShadow: '1px 1px 0 #fff' }}>
              ⚙️ CONFIGURACIÓN
            </h3>
            
            <div style={{ display: 'grid', gap: '14px' }}>
              <div>
                <div className="label">📍 LATITUD</div>
                <input
                  type="number"
                  step="0.0001"
                  value={lat}
                  onChange={(e) => setLat(parseFloat(e.target.value) || 0)}
                  className="pixel-input"
                />
              </div>
              
              <div>
                <div className="label">📍 LONGITUD</div>
                <input
                  type="number"
                  step="0.0001"
                  value={lon}
                  onChange={(e) => setLon(parseFloat(e.target.value) || 0)}
                  className="pixel-input"
                />
              </div>
              
              <div>
                <div className="label">🔍 ZOOM</div>
                <select
                  value={zoom}
                  onChange={(e) => setZoom(e.target.value)}
                  className="pixel-select"
                >
                  <option value="close">Cercano (200m)</option>
                  <option value="medium">Medio (2km)</option>
                  <option value="far">Lejano (20km)</option>
                </select>
              </div>
              
              <div>
                <div className="label">🌍 PROVEEDOR</div>
                <select
                  value={provider}
                  onChange={(e) => setProvider(e.target.value)}
                  className="pixel-select"
                >
                  <option value="openstreetmap_topo">OpenTopoMap</option>
                  <option value="openstreetmap">OpenStreetMap</option>
                </select>
              </div>
              
              <div style={{ display: 'flex', alignItems: 'center', gap: '10px' }}>
                <input
                  type="checkbox"
                  id="showPointer"
                  checked={showPointer}
                  onChange={(e) => setShowPointer(e.target.checked)}
                  style={{ width: '20px', height: '20px' }}
                />
                <label htmlFor="showPointer" className="label" style={{ margin: 0 }}>
                  📌 Mostrar puntero
                </label>
              </div>
              
              <button
                onClick={generateMap}
                disabled={isGenerating}
                className="pixel-button"
                style={{ marginTop: '10px' }}
              >
                {isGenerating ? '⏳ GENERANDO...' : '🎮 GENERAR MAPA'}
              </button>
              
              {progress && (
                <div style={{
                  background: '#000',
                  border: '2px solid #0f0',
                  padding: '10px',
                  color: '#0f0',
                  fontFamily: 'VT323, monospace',
                  fontSize: '14px'
                }}>
                  {progress}
                </div>
              )}
            </div>
          </div>
          
          {/* Panel de vista previa */}
          <div className="mc-panel">
            <h3 style={{ color: '#404040', margin: '0 0 16px 0', fontSize: '16px', textShadow: '1px 1px 0 #fff' }}>
              🖼️ VISTA PREVIA
            </h3>
            
            <div style={{
              width: '100%',
              aspectRatio: '1',
              background: '#2a2a2a',
              border: '4px solid',
              borderColor: '#1a1a1a #4a4a4a #4a4a4a #1a1a1a',
              display: 'flex',
              alignItems: 'center',
              justifyContent: 'center',
              position: 'relative',
              overflow: 'hidden'
            }}>
              {mapDataUrl ? (
                <div style={{ position: 'relative' }}>
                  <img
                    src={mapDataUrl}
                    alt="Minecraft Map"
                    style={{
                      maxWidth: '100%',
                      maxHeight: '100%',
                      imageRendering: 'pixelated'
                    }}
                  />
                  {showPointer && (
                    <svg
                      style={{
                        position: 'absolute',
                        top: '50%',
                        left: '50%',
                        transform: 'translate(-50%, -50%)',
                        width: '48px',
                        height: '48px',
                        pointerEvents: 'none'
                      }}
                      viewBox="-24 -24 48 48"
                    >
                      <MinecraftPointer x={0} y={0} size={24} />
                    </svg>
                  )}
                </div>
              ) : (
                <div style={{
                  color: '#666',
                  fontFamily: 'VT323, monospace',
                  fontSize: '18px',
                  textAlign: 'center',
                  padding: '20px'
                }}>
                  Presiona "GENERAR MAPA"<br/>
                  para crear tu mapa<br/>
                  estilo Minecraft
                </div>
              )}
            </div>
            
            {mapDataUrl && (
              <button
                onClick={downloadMap}
                className="pixel-button"
                style={{ width: '100%', marginTop: '16px' }}
              >
                💾 DESCARGAR PNG
              </button>
            )}
          </div>
        </div>
        
        {/* Ubicaciones de ejemplo */}
        <div className="mc-panel" style={{ marginTop: '20px' }}>
          <h3 style={{ color: '#404040', margin: '0 0 12px 0', fontSize: '14px', textShadow: '1px 1px 0 #fff' }}>
            📍 UBICACIONES DE EJEMPLO
          </h3>
          <div style={{ display: 'flex', gap: '10px', flexWrap: 'wrap' }}>
            {[
              { name: 'Buenos Aires', lat: -34.6037, lon: -58.3816 },
              { name: 'Mendoza', lat: -32.8895, lon: -68.8458 },
              { name: 'Bariloche', lat: -41.1335, lon: -71.3103 },
              { name: 'Córdoba', lat: -31.4201, lon: -64.1888 },
              { name: 'Ushuaia', lat: -54.8019, lon: -68.3030 },
            ].map((loc) => (
              <button
                key={loc.name}
                onClick={() => { setLat(loc.lat); setLon(loc.lon); }}
                className="pixel-button"
                style={{ padding: '8px 16px', fontSize: '14px' }}
              >
                {loc.name}
              </button>
            ))}
          </div>
        </div>
      </div>
    </div>
  );
}
