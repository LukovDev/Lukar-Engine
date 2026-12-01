#
# shadercross.py - Скрипт компиляции HLSL-шейдеров. Является дополнением к основной системе сборки.
#
# Этот скрипт должен быть запущен в каталоге "<build-dir>/tools/" и перед build.py
# Скрипт использует настройки config.json и инструменты из основной системы сборки программы!
# Скрипт поддерживает такой же набор консольных аргументов как и система сборки.
#


# Импортируем:
import os
import sys
import json
import time
import shutil
import subprocess
from threading import Lock
from concurrent.futures import ThreadPoolExecutor

from build import Vars, find_files, get_file_hash, collect_all_includes, log, log_error


# Какие форматы шейдеров генерировать:
TARGETS = ("spv", "dxil", "msl")


# Класс глобальных переменных:
class ShaderState:
    clear_build: bool = False
    compiled_count: int = 0
    failed: bool = False
    lock = Lock()


# Определить путь до shadercross в зависимости от ОС:
def resolve_shadercross(tools_dir: str) -> str:
    if sys.platform == "win32":
        local_exe = os.path.join(tools_dir, "shadercross", "shadercross.exe")
        if os.path.isfile(local_exe): return local_exe
        log_error(f"Local shadercross not found at \"{local_exe}\"!", False)
    else:
        sys_bin = shutil.which("shadercross")
        if sys_bin: return sys_bin
        log_error(
            "\"shadercross\" is not installed in the system!\n"
            "Please run the toolchain installation script for Linux/macOS first.",
            False
        )
    return "shadercross"


# Сгенерировать уникальное имя выходного файла с учётом пути:
def get_output_prefix(src_path: str, out_dir: str) -> str:
    return os.path.join(out_dir, os.path.basename(src_path))


# Определить стадию шейдера и точку входа по имени файла:
def detect_stage_and_entry(filename: str) -> tuple[str, str]:
    lower = filename.lower()
    if ".vert." in lower or ".vs." in lower:  # Vertex shader program.
        return "vertex", "VSMain"
    if ".comp." in lower or ".cs." in lower:  # Compute shader program.
        return "compute", "CSMain"
    return "fragment", "PSMain"  # Fragment shader program.


# Загрузить метаданные шейдеров из папки obj:
def load_shader_metadata(meta_path: str) -> dict:
    if not os.path.isfile(meta_path):  # Файла нету.
        ShaderState.clear_build = True
        data = {"files": {}}
        with open(meta_path, "w+", encoding="utf-8") as f:
            json.dump(data, f)
        return data
    try:
        with open(meta_path, "r", encoding="utf-8") as f:
            data = json.load(f)
        if "files" not in data:  # Списка файлов нет в метаданных.
            ShaderState.clear_build = True
            return {"files": {}}
        return data
    except Exception:
        ShaderState.clear_build = True
        return {"files": {}}


# Атомарно сохранить метаданные шейдеров:
def save_shader_metadata(meta_path: str, data: dict) -> None:
    tmp_path = meta_path + ".tmp"
    with open(tmp_path, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=4)
    os.replace(tmp_path, meta_path)


# Компилировать один HLSL-шейдер в TARGETS форматы:
def compile_shader(src_path: str, out_dir: str, sc_bin: str) -> None:
    try:
        base_name = os.path.basename(src_path)
        stage, entry = detect_stage_and_entry(base_name)
        prefix = get_output_prefix(src_path, out_dir)

        log(f"  [HLSL] {src_path}")

        for ext in TARGETS:
            out_file = f"{prefix}.{ext}"
            args = [sc_bin, src_path, "-s", "HLSL", "-t", stage, "-e", entry, "-o", out_file]
            subprocess.run(args, text=True, check=True)

        with ShaderState.lock:
            ShaderState.compiled_count += 1
    except subprocess.CalledProcessError:
        ShaderState.failed = True
    except Exception as err:
        log(f"ShaderSystem: [!] Error compiling \"{src_path}\": {err}")
        ShaderState.failed = True


# Основная функция:
def main() -> None:
    tools_dir = os.path.abspath(os.getcwd())  # Запоминаем "<build-dir>/tools/" до смены директории.

    # Разбор аргументов командной строки:
    skip = False
    for i, arg in enumerate(sys.argv[1:], start=1):
        if skip:
            skip = False
            continue
        if arg in ("-c", "-clear"):
            ShaderState.clear_build = True
        elif arg in ("-cfg", "-config") and i + 1 < len(sys.argv):
            Vars.config_file = sys.argv[i + 1]
            skip = True
        elif arg in ("-h", "-help"):
            print(
                "\n+ ShaderCompiler arguments:\n"
                "| [-c] / [-clear]    - Recompile all shaders.\n"
                "| [-cfg] / [-config] - Specify build config file.\n"
            )
            sys.exit(0)

    os.chdir("../../")  # Поднимаемся в корень проекта.
    Vars.init_vars(Vars.config_file)
    if Vars.build_cfgfail:
        log_error(Vars.build_cfgfail_except, False)

    # Проверяем наличие shadercross (локальный на Windows, системный на Linux и macOS):
    sc_bin = resolve_shadercross(tools_dir)

    # Настройки:
    obj_full_dn = os.path.join(Vars.build_dn, Vars.obj_dn)        # Папка obj файлов сборки.
    shaders_out_dn = os.path.join(obj_full_dn, "shaders")         # Папка скомпилированных шейдеров.
    meta_path = os.path.join(shaders_out_dn, "shadercross.json")  # Путь до файла метаданных.

    # Восстанавливаем папку скомпилированных шейдеров если её нету:
    os.makedirs(shaders_out_dn, exist_ok=True)

    old_meta = load_shader_metadata(meta_path)
    old_files = {} if ShaderState.clear_build else old_meta.get("files", {})

    # Начало компиляции:

    # 1. Ищем все .hlsl файлы в source-dirs из конфига:
    all_shaders = []
    for src_dir in Vars.src_dp:
        if not os.path.isdir(src_dir):
            log_error(f"Source directory \"{src_dir}\" not found.", False)
        for path in find_files(src_dir, "hlsl"):
            if path not in all_shaders: all_shaders.append(path)

    # 2. Строим новые метаданные (хэш самого .hlsl + хэши всех вложенных #include):
    inc_dirs = Vars.includes + Vars.src_dp
    new_files = {}
    to_compile = []
    valid_outputs = set()

    for path in all_shaders:
        prefix = get_output_prefix(path, shaders_out_dn)
        expected_outputs = [f"{prefix}.{ext}" for ext in TARGETS]
        valid_outputs.update(os.path.abspath(p) for p in expected_outputs)

        cur_hash = get_file_hash(path)
        cur_deps = collect_all_includes(path, inc_dirs=inc_dirs)
        new_files[path] = {"hash": cur_hash, "deps": cur_deps}

        # Проверяем, нужно ли перекомпилировать шейдер:
        need_compile = False
        if path not in old_files:
            need_compile = True
        elif old_files[path].get("hash") != cur_hash or old_files[path].get("deps") != cur_deps:
            need_compile = True
        elif not all(os.path.isfile(out_p) for out_p in expected_outputs):
            need_compile = True

        if need_compile: to_compile.append(path)

    # 3. Поддерживаем чистоту в obj/shaders/: удаляем файлы от удалённых шейдеров (или при -clear):
    for fname in os.listdir(shaders_out_dn):
        full_p = os.path.abspath(os.path.join(shaders_out_dn, fname))
        if os.path.isfile(full_p) and (ShaderState.clear_build or full_p not in valid_outputs) and fname != meta_path:
            os.remove(full_p)

    # 4. Запускаем компиляцию изменённых шейдеров:
    start_time = time.time()
    if to_compile:  # Если есть что компилировать:
        log(f"{' COMPILING SHADERS ':-^80}")

        if Vars.m_threads:  # Используем многопоточность, если основная система сборки использует его:
            with ThreadPoolExecutor(max_workers=os.cpu_count() or 1) as exc:
                list(exc.map(lambda p: compile_shader(p, shaders_out_dn, sc_bin), to_compile))
        else:  # Иначе в одном потоке по одному:
            for path in to_compile: compile_shader(path, shaders_out_dn, sc_bin)

        # Если компилировать не получилось:
        if ShaderState.failed:
            log_error("Shader compilation failed!")

        log(f"Shaders compiled ({ShaderState.compiled_count}): {time.time() - start_time:.2f}s")

    # 5. Сохраняем актуальные метаданные в obj/shaders_metadata.json:
    save_shader_metadata(meta_path, {"files": new_files})


# Если этот скрипт запускают:
if __name__ == "__main__":
    main()
