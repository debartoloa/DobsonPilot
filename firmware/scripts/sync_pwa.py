import gzip
import os
import shutil

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
FW_DIR = os.path.abspath(os.path.join(SCRIPT_DIR, ".."))
PWA_SRC = os.path.abspath(os.path.join(FW_DIR, ".."))
DATA_DST = os.path.join(FW_DIR, "data")

SKIP_DIRS = {".git", "node_modules", "test", "docs", ".github", "firmware", "flasher"}
SKIP_FILES = {"package.json", "package-lock.json", ".gitignore", "README.md", "CHANGELOG.md", "astronomy.browser.min.js"}
GZIP_EXTS = {".html", ".css", ".js", ".json", ".svg"}
MAX_SPIFFS_PATH = 30  # mkspiffs default SPIFFS_OBJ_NAME_LEN is 32 (31 chars + NUL)


def sync():
    if os.path.exists(DATA_DST):
        shutil.rmtree(DATA_DST)
    os.makedirs(DATA_DST, exist_ok=True)

    total_bytes = 0
    file_count = 0
    short_idx = 0
    route_map = []

    for root, dirs, files in os.walk(PWA_SRC):
        dirs[:] = [d for d in dirs if d not in SKIP_DIRS]
        rel_root = os.path.relpath(root, PWA_SRC)
        for fname in files:
            if fname in SKIP_FILES:
                continue
            src_path = os.path.join(root, fname)
            rel_path = fname if rel_root == "." else os.path.join(rel_root, fname)
            uri_path = "/" + rel_path.replace("\\", "/")

            _, ext = os.path.splitext(fname)
            use_gzip = ext.lower() in GZIP_EXTS
            spiffs_rel = uri_path + (".gz" if use_gzip else "")

            if len(spiffs_rel) > MAX_SPIFFS_PATH:
                mapped_rel = f"/d/{short_idx}" + (".gz" if use_gzip else "")
                short_idx += 1
                route_map.append(f"{uri_path}\t{mapped_rel}\n")
                dst_path = os.path.join(DATA_DST, mapped_rel.lstrip("/").replace("/", os.sep))
            else:
                dst_path = os.path.join(DATA_DST, spiffs_rel.lstrip("/").replace("/", os.sep))

            os.makedirs(os.path.dirname(dst_path), exist_ok=True)

            if use_gzip:
                with open(src_path, "rb") as f_in:
                    raw = f_in.read()
                with gzip.open(dst_path, "wb", compresslevel=9) as f_out:
                    f_out.write(raw)
            else:
                shutil.copy2(src_path, dst_path)

            total_bytes += os.path.getsize(dst_path)
            file_count += 1

    if route_map:
        map_path = os.path.join(DATA_DST, "d", "map.txt")
        os.makedirs(os.path.dirname(map_path), exist_ok=True)
        with open(map_path, "w", encoding="utf-8", newline="\n") as f_map:
            f_map.writelines(route_map)
        total_bytes += os.path.getsize(map_path)

    print(f"Synced {file_count} files ({short_idx} mapped) -> {total_bytes / 1024:.2f} KB (SPIFFS budget: 704.00 KB)")


if __name__ == "__main__":
    sync()
