from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).parents[1]
SOURCE = ROOT / "TP-TPA-2026.ino"
OUTPUT = Path(__file__).parent / "capturas-codigo"
OUTPUT.mkdir(exist_ok=True)

WIDTH, HEIGHT = 1920, 1080
BACKGROUND = "#08131f"
EDITOR = "#111d2a"
GUTTER = "#172b3d"
TEXT = "#e8f1f5"
MUTED = "#7e9aaa"
CYAN = "#51d6e8"
GREEN = "#7ee2a8"
ORANGE = "#ffb454"
MONO = "/usr/share/fonts/google-noto-vf/NotoSansMono[wght].ttf"
MONO_BOLD = MONO


def code_color(line: str) -> str:
    stripped = line.strip()
    if stripped.startswith("//") or stripped.startswith("/*") or stripped.startswith("*"):
        return GREEN
    if stripped.startswith("#include") or stripped.startswith("#define"):
        return CYAN
    if "Serial" in line or "servidor" in line or "WiFi" in line:
        return ORANGE
    return TEXT


def render(name: str, title: str, start: int, end: int) -> None:
    lines = SOURCE.read_text(encoding="utf-8").splitlines()
    selected = lines[start - 1:end]
    image = Image.new("RGB", (WIDTH, HEIGHT), BACKGROUND)
    draw = ImageDraw.Draw(image)
    title_font = ImageFont.truetype(MONO_BOLD, 38)
    line_height = min(38, (HEIGHT - 330) // max(1, len(selected)))
    code_font = ImageFont.truetype(MONO, max(16, line_height - 8))
    number_font = ImageFont.truetype(MONO, max(14, line_height - 9))

    draw.rectangle((0, 0, WIDTH, 16), fill=CYAN)
    draw.text((90, 62), title, font=title_font, fill=TEXT)
    draw.text(
        (90, 120),
        "TP-TPA-2026.ino  ·  captura del código para la presentación",
        font=ImageFont.truetype(MONO, 22),
        fill=MUTED,
    )
    draw.rounded_rectangle((70, 190, WIDTH - 70, HEIGHT - 70), radius=22, fill=EDITOR)
    draw.rectangle((70, 190, 180, HEIGHT - 70), fill=GUTTER)

    y = 225
    for index, line in enumerate(selected, start=start):
        draw.text((100, y), f"{index:>4}", font=number_font, fill=MUTED)
        draw.text((215, y), line[:95], font=code_font, fill=code_color(line))
        y += line_height

    image.save(OUTPUT / name)


def line_of(marker: str) -> int:
    lines = SOURCE.read_text(encoding="utf-8").splitlines()
    for number, line in enumerate(lines, start=1):
        if line.startswith(marker):
            return number
    raise SystemExit(f"marker not found: {marker}")


setup_start = line_of("void setup()")
loop_start = line_of("void loop()")
render("01-setup.png", "Inicialización y configuración del ESP32",
       setup_start, loop_start - 1)

clock_start = line_of("void manejarAjustarReloj()")
routes_start = line_of("void configurarServidorWeb()")
routes_end = line_of("void iniciarServidorWebSiListo()") - 1
render("02-web.png", "Servidor web, RTC y rutas de control",
       clock_start, routes_end)
