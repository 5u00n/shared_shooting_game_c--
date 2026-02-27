#include "Renderer.h"

// Perlin noise-like procedural texture generation
static Image GenImagePerlinNoise(int width, int height, float scale) {
  Image img = GenImageColor(width, height, BLACK);
  unsigned char *pixels = (unsigned char *)img.data;

  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      float nx = (float)x / width * scale;
      float ny = (float)y / height * scale;

      // Simple Perlin-like noise using sine/cosine
      float noise = sinf(nx * 10.0f) * cosf(ny * 10.0f);
      noise = (noise + 1.0f) / 2.0f; // Normalize to 0-1

      unsigned char value = (unsigned char)(noise * 255);

      int pixelIndex = (y * width + x) * 4;
      pixels[pixelIndex] = value;     // R
      pixels[pixelIndex + 1] = value; // G
      pixels[pixelIndex + 2] = value; // B
      pixels[pixelIndex + 3] = 255;   // A
    }
  }

  return img;
}

// Generate metallic surface texture
static Image GenImageMetallic(int width, int height, Color baseColor) {
  Image img = GenImageColor(width, height, baseColor);
  unsigned char *pixels = (unsigned char *)img.data;

  // Add random scratches and wear
  for (int i = 0; i < width * height / 100; i++) {
    int x = GetRandomValue(0, width - 1);
    int y = GetRandomValue(0, height - 1);
    int length = GetRandomValue(10, 50);

    for (int j = 0; j < length && x + j < width; j++) {
      int pixelIndex = (y * width + (x + j)) * 4;
      unsigned char darkness = GetRandomValue(50, 150);
      pixels[pixelIndex] = (pixels[pixelIndex] * darkness) / 255;
      pixels[pixelIndex + 1] = (pixels[pixelIndex + 1] * darkness) / 255;
      pixels[pixelIndex + 2] = (pixels[pixelIndex + 2] * darkness) / 255;
    }
  }

  return img;
}

// Generate concrete/rough texture
static Image GenImageConcrete(int width, int height) {
  Image img = GenImagePerlinNoise(width, height, 4.0f);
  unsigned char *pixels = (unsigned char *)img.data;

  // Add concrete-like patterns
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      unsigned char current = pixels[(y * width + x) * 4];

      // Add grid pattern (concrete blocks)
      if ((x % 32 < 2) || (y % 32 < 2)) {
        current = (current * 80) / 100;
      }

      // Add cracks
      if ((x % 64 == 32) && (y % 64 == 32)) {
        current = (current * 60) / 100;
      }

      pixels[(y * width + x) * 4] = current;
      pixels[(y * width + x) * 4 + 1] = current;
      pixels[(y * width + x) * 4 + 2] = current;
    }
  }

  return img;
}

// Generate normal map from height map
static Image GenImageNormalMap(int width, int height) {
  Image img = GenImageColor(width, height, (Color){128, 128, 255, 255});
  unsigned char *pixels = (unsigned char *)img.data;

  // Create a simple normal map (neutral blue with some variation)
  for (int y = 1; y < height - 1; y++) {
    for (int x = 1; x < width - 1; x++) {
      // Simple Sobel-like edge detection for normal direction
      float dx = (float)(GetRandomValue(0, 100) - 50) / 100.0f;
      float dy = (float)(GetRandomValue(0, 100) - 50) / 100.0f;

      // Encode normal: X=Red, Y=Green, Z=Blue
      unsigned char nx = (unsigned char)((dx + 1.0f) * 127.5f);
      unsigned char ny = (unsigned char)((dy + 1.0f) * 127.5f);
      unsigned char nz = 255; // Z is usually up

      int pixelIndex = (y * width + x) * 4;
      pixels[pixelIndex] = nx;
      pixels[pixelIndex + 1] = ny;
      pixels[pixelIndex + 2] = nz;
      pixels[pixelIndex + 3] = 255;
    }
  }

  return img;
}

// Generate roughness map (grayscale)
static Image GenImageRoughness(int width, int height, float roughness) {
  Image img = GenImageColor(width, height, {
      (unsigned char)(roughness * 255), 
      (unsigned char)(roughness * 255),
      (unsigned char)(roughness * 255), 
      255
  });

  unsigned char *pixels = (unsigned char *)img.data;
  for (int i = 0; i < width * height; i++) {
    unsigned char variation = GetRandomValue(100, 156);
    int idx = i * 4;
    pixels[idx] = (pixels[idx] * variation) / 255;
    pixels[idx + 1] = (pixels[idx + 1] * variation) / 255;
    pixels[idx + 2] = (pixels[idx + 2] * variation) / 255;
  }

  return img;
}

void AdvancedRenderer::LoadDefaultMaterials() {
  // Create neon cyan material (bright, metallic)
  Image neonAlbedo =
      GenImageColor(256, 256, (Color){0, 255, 200, 255});
  neonMaterial.albedo = LoadTextureFromImage(neonAlbedo);
  UnloadImage(neonAlbedo);

  Image neonNormal = GenImageNormalMap(256, 256);
  neonMaterial.normal = LoadTextureFromImage(neonNormal);
  UnloadImage(neonNormal);

  Image neonRough = GenImageRoughness(256, 256, 0.15f);
  neonMaterial.roughness = LoadTextureFromImage(neonRough);
  UnloadImage(neonRough);

  Image neonMetal = GenImageColor(256, 256, (Color){255, 255, 255, 255});
  neonMaterial.metallic = LoadTextureFromImage(neonMetal);
  UnloadImage(neonMetal);

  neonMaterial.roughnessValue = 0.15f;
  neonMaterial.metallicValue = 0.95f;
  neonMaterial.isLoaded = true;

  // Create metallic material (industrial)
  Image metalAlbedo =
      GenImageMetallic(256, 256, (Color){180, 180, 180, 255});
  defaultMaterial.albedo = LoadTextureFromImage(metalAlbedo);
  UnloadImage(metalAlbedo);

  Image metalNormal = GenImageNormalMap(256, 256);
  defaultMaterial.normal = LoadTextureFromImage(metalNormal);
  UnloadImage(metalNormal);

  Image metalRough = GenImageRoughness(256, 256, 0.35f);
  defaultMaterial.roughness = LoadTextureFromImage(metalRough);
  UnloadImage(metalRough);

  Image metalMetal = GenImageColor(256, 256, (Color){200, 200, 200, 255});
  defaultMaterial.metallic = LoadTextureFromImage(metalMetal);
  UnloadImage(metalMetal);

  defaultMaterial.roughnessValue = 0.35f;
  defaultMaterial.metallicValue = 0.7f;
  defaultMaterial.isLoaded = true;

  // Create concrete material (rough, non-metallic)
  Image concreteAlbedo = GenImageConcrete(256, 256);
  metallicMaterial.albedo = LoadTextureFromImage(concreteAlbedo);
  UnloadImage(concreteAlbedo);

  Image concreteNormal = GenImageNormalMap(256, 256);
  metallicMaterial.normal = LoadTextureFromImage(concreteNormal);
  UnloadImage(concreteNormal);

  Image concreteRough = GenImageRoughness(256, 256, 0.8f);
  metallicMaterial.roughness = LoadTextureFromImage(concreteRough);
  UnloadImage(concreteRough);

  Image concreteMetal = GenImageColor(256, 256, BLACK);
  metallicMaterial.metallic = LoadTextureFromImage(concreteMetal);
  UnloadImage(concreteMetal);

  metallicMaterial.roughnessValue = 0.8f;
  metallicMaterial.metallicValue = 0.0f;
  metallicMaterial.isLoaded = true;
}
