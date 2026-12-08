import json
import subprocess
from pathlib import Path
from urllib.parse import quote, unquote

# TODO: hacer que esto se ejecute con multiples hilos porque es MUUUUUUUYYYYYYY LENTOOOOOOOOO

COLOR_KEYS = ("basecolor", "albedo", "emissive")
EXT = "KHR_texture_basisu"

carpeta = Path("assets/")

# Ignoramos los .gltf que generamos nosotros, o se reprocesarían
archivos = [a for a in carpeta.glob("**/*.gltf") if not a.stem.endswith("_ktx2")]

for archivo in archivos:
    with open(archivo, "r", encoding="utf-8") as f:
        gltf = json.load(f)

    convertidas = set()  # índices de imágenes que pasaron a ktx2

    for i, image in enumerate(gltf.get("images", [])):
        uri = image.get("uri")
        if not uri or uri.lower().endswith(".ktx2"):
            continue

        origen = archivo.parent / unquote(uri)
        destino = origen.with_suffix(".ktx2")

        if not destino.exists():
            nombre = origen.name.lower()
            es_color = any(k in nombre for k in COLOR_KEYS)
            oetf = "srgb" if es_color else "linear"
            print(origen.name, "->", oetf)

            subprocess.run([
                "toktx", "--t2",
                "--encode", "uastc",
                "--uastc_quality", "2",
                "--genmipmap",
                "--assign_oetf", oetf,
                str(destino), str(origen),
            ], check=True)

        # Actualizamos el glTF (aunque el .ktx2 ya existiera)
        image["uri"] = quote(Path(unquote(uri)).with_suffix(".ktx2").as_posix())
        image["mimeType"] = "image/ktx2"
        convertidas.add(i)

    # Las texturas que usaban esas imágenes pasan a la extensión
    for tex in gltf.get("textures", []):
        src = tex.get("source")
        if src in convertidas:
            tex.setdefault("extensions", {})[EXT] = {"source": src}
            del tex["source"]

    if convertidas:
        for key in ("extensionsUsed", "extensionsRequired"):
            lista = gltf.setdefault(key, [])
            if EXT not in lista:
                lista.append(EXT)

        salida = archivo.with_name(archivo.stem + "_ktx2.gltf")
        with open(salida, "w", encoding="utf-8") as f:
            json.dump(gltf, f, indent=2)
        print("Guardado:", salida)