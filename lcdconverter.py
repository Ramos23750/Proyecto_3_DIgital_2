from PIL import Image
import os

# 1. Configuración: Nombre de tu archivo de imagen
# Asegúrate de que la imagen esté en la misma carpeta que este script
nombre_imagen = "sprite_f1_car.png"
nombre_archivo_salida = "sprite_f1_car.txt"

try:
    # Abrir la imagen y convertir a RGB
    img = Image.open(nombre_imagen).convert("RGB")
    ancho, alto = img.size

    # 2. Abrir el archivo de texto para escribir
    with open(nombre_archivo_salida, "w") as f:
        f.write(f"// Imagen: {nombre_imagen} | Tamaño: {ancho}x{alto}\n")
        f.write(f"const uint16_t f1_car[{ancho * alto}] = {{\n")

        # 3. Recorrer cada píxel
        for y in range(alto):
            linea = "    "
            for x in range(ancho):
                r, g, b = img.getpixel((x, y))
                
                # Conversión a RGB565 (16 bits)
                r5 = (r >> 3) & 0x1F
                g6 = (g >> 2) & 0x3F
                b5 = (b >> 3) & 0x1F
                
                # Cambiamos a Big-Endian (el formato que tu pantalla espera)
                rgb565 = (r5 << 11) | (g6 << 5) | b5
                
                linea += f"0x{rgb565:04X}, "
            
            # Escribir la línea de píxeles en el archivo
            f.write(linea + "\n")

        f.write("};\n")

    print(f"✅ ¡Éxito! Los datos se han guardado en: {os.path.abspath(nombre_archivo_salida)}")

except FileNotFoundError:
    print(f"❌ Error: No se encontró el archivo '{nombre_imagen}'.")
    print("Asegúrate de estar en la carpeta correcta o usa la ruta completa.")
except Exception as e:
    print(f"❌ Ocurrió un error inesperado: {e}")