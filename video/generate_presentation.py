from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).parent
SLIDES = ROOT / 'slides'
SLIDES.mkdir(exist_ok=True)
W, H = 1920, 1080
BG = '#08131f'
PANEL = '#10283a'
PANEL2 = '#15384d'
CYAN = '#51d6e8'
GREEN = '#55d18a'
ORANGE = '#ffb454'
RED = '#ff6b6b'
WHITE = '#f4f8fb'
MUTED = '#b6c9d5'
FONT = '/usr/share/fonts/julietaula-montserrat-fonts/Montserrat-Regular.otf'
BOLD = '/usr/share/fonts/julietaula-montserrat-fonts/Montserrat-Bold.otf'
SEMIBOLD = '/usr/share/fonts/julietaula-montserrat-fonts/Montserrat-SemiBold.otf'

def f(size, bold=False):
    return ImageFont.truetype(BOLD if bold else FONT, size)

def wrap(draw, text, font, width):
    words = text.split()
    lines, current = [], ''
    for word in words:
        candidate = word if not current else current + ' ' + word
        if draw.textbbox((0,0), candidate, font=font)[2] <= width:
            current = candidate
        else:
            if current: lines.append(current)
            current = word
    if current: lines.append(current)
    return lines

def text(draw, xy, value, size=34, color=WHITE, bold=False, max_width=None, spacing=10):
    font = f(size, bold)
    x, y = xy
    if max_width:
        lines=[]
        for paragraph in value.split('\n'):
            lines.extend(wrap(draw, paragraph, font, max_width) or [''])
        draw.multiline_text((x,y), '\n'.join(lines), font=font, fill=color, spacing=spacing)
        return len(lines) * (size + spacing)
    draw.text((x,y), value, font=font, fill=color)
    return size

def rounded(draw, box, fill=PANEL, outline=None, radius=24, width=2):
    draw.rounded_rectangle(box, radius=radius, fill=fill, outline=outline, width=width)

def base(title, section, number):
    im = Image.new('RGB', (W,H), BG)
    d = ImageDraw.Draw(im)
    d.rectangle((0,0,W,14), fill=CYAN)
    text(d, (90, 52), f'{number:02d}  {section.upper()}', 22, CYAN, True)
    text(d, (90, 105), title, 60, WHITE, True, max_width=1500)
    text(d, (90, 1010), 'Alimentador automático para mascotas  ·  ESP32  ·  Wokwi', 20, MUTED)
    return im, d

def save(im, n):
    path = SLIDES / f'{n:02d}.png'
    im.save(path, quality=95)
    return path

# 1 Cover
im = Image.new('RGB',(W,H),BG); d=ImageDraw.Draw(im)
d.rectangle((0,0,W,14), fill=CYAN)
text(d,(100,160),'TRABAJO PRÁCTICO · ENTREGA 2',28,CYAN,True)
text(d,(100,255),'Alimentador\nautomático\npara mascotas',82,WHITE,True,1000,14)
text(d,(105,585),'ESP32  +  Wokwi  +  Wi-Fi',34,MUTED,False)
# simple feeder illustration
rounded(d,(1260,240,1750,760),PANEL, CYAN, 36, 3)
d.rectangle((1330,310,1680,500), fill='#274f62', outline=CYAN, width=4)
d.polygon([(1330,500),(1680,500),(1600,650),(1410,650)], fill='#d7a15d')
d.ellipse((1430,610,1580,710), fill=ORANGE)
d.line((1510,650,1510,820), fill=CYAN, width=18)
d.arc((1390,730,1630,930),180,360, fill=GREEN, width=12)
text(d,(1360,810),'ESP32',34,WHITE,True)
text(d,(100,900),'Presentación del proyecto',28,MUTED)
save(im,1)

# 2 Problem
im,d=base('Un problema cotidiano','Problema',2)
rounded(d,(90,235,920,850),PANEL)
text(d,(140,285),'¿Qué ocurre?',36,ORANGE,True)
text(d,(140,360),'• Los dueños se ausentan.\n• Los horarios pueden olvidarse.\n• Una porción excesiva genera desperdicio.\n• No se conoce el nivel del depósito.',34,WHITE,False,680,18)
rounded(d,(1040,235,1830,850),PANEL2)
text(d,(1090,285),'Objetivo',36,GREEN,True)
text(d,(1090,370),'Automatizar la entrega de\nalimento y permitir el\ncontrol local y remoto.',50,WHITE,True,650,18)
text(d,(1090,620),'Dos horarios · Dosis configurables\nAlertas · Alimentación manual',30,MUTED,False,650,16)
save(im,2)

# 3 Solution architecture
im,d=base('De la necesidad a la solución','Solución',3)
# flow boxes
boxes=[('SENSAR','HC-SR04\nNivel del depósito'),('DECIDIR','RTC + ESP32\nHorarios y reglas'),('ACTUAR','Servo\nCompuerta'),('INFORMAR','LCD + LEDs\nBuzzer + Web')]
xs=[100,570,1040,1510]
for i,(head,body) in enumerate(boxes):
    rounded(d,(xs[i],350,xs[i]+310,680),PANEL2,CYAN,24,3)
    text(d,(xs[i]+35,400),head,28,CYAN,True)
    text(d,(xs[i]+35,500),body,28,WHITE,False,240,14)
    if i<3:
        d.line((xs[i]+310,515,xs[i+1]-25,515), fill=ORANGE, width=8)
        d.polygon([(xs[i+1]-25,515),(xs[i+1]-50,500),(xs[i+1]-50,530)], fill=ORANGE)
text(d,(100,790),'El ESP32 integra medición, decisión, accionamiento e interacción.',34,WHITE,True)
save(im,3)

# 4 Circuit
im,d=base('Circuito y componentes','Circuito',4)
# ESP board
rounded(d,(130,320,520,800),PANEL2,CYAN,30,3)
text(d,(220,375),'ESP32',52,WHITE,True)
text(d,(200,475),'GPIO 5 / 18  HC-SR04\nGPIO 19      Servo\nGPIO 27      Botón\nGPIO 34      Potenciómetro\nGPIO 21 / 22 I2C\nGPIO 25 / 26 / 33 Alertas',25,MUTED,False,300,12)
components=[('HC-SR04','Sensor de nivel',CYAN),( 'Servo','Actuador PWM',ORANGE),('LCD + RTC','I2C',GREEN),('Botón + pot','Entradas',ORANGE),('LEDs + buzzer','Alertas',RED)]
for i,(a,b,c) in enumerate(components):
    y=220+i*145
    rounded(d,(750,y,1740,y+105),PANEL,c,20,3)
    text(d,(800,y+18),a,30,WHITE,True)
    text(d,(1220,y+22),b,27,MUTED)
text(d,(100,910),'El circuito cumple entradas, salidas, sensor, actuador, PWM e interacción.',29,WHITE,True)
save(im,4)

# 5 Operation flow
im,d=base('Cómo funciona una alimentación','Funcionamiento',5)
steps=[('01','Hora programada\no botón'),('02','Verificar\nnivel'),('03','Abrir\ncompuerta'),('04','Actualizar\nestado')]
for i,(num,label) in enumerate(steps):
    x=110+i*450
    d.ellipse((x,330,x+120,450), fill=CYAN)
    text(d,(x+38,362),num,31,BG,True)
    rounded(d,(x-20,510,x+320,700),PANEL2,WHITE,20,2)
    text(d,(x+15,560),label,31,WHITE,True,280,12)
    if i<3:
        d.line((x+120,390,x+425,390), fill=ORANGE, width=7)
        d.polygon([(x+425,390),(x+400,375),(x+400,405)], fill=ORANGE)
rounded(d,(245,800,1675,925),PANEL,RED,18,2)
text(d,(285,840),'Si el nivel es bajo: bloquear + LED rojo + buzzer + mensaje web',30,RED,True)
save(im,5)

# 6 Software
im,d=base('Código y control remoto','Software',6)
rounded(d,(100,240,860,870),PANEL)
text(d,(150,290),'Lógica principal',34,CYAN,True)
text(d,(150,370),'• Preferences: guarda horarios\n• RTC: conserva la hora\n• WebServer: recibe acciones\n• Servo: dosifica\n• Debounce: evita pulsaciones dobles\n• Intervalo de seguridad: 30 s',31,WHITE,False,620,18)
rounded(d,(980,240,1815,870),PANEL2,GREEN,24,3)
text(d,(1040,290),'Servidor web',34,GREEN,True)
text(d,(1040,380),'/  configuración\n/save  guardar horarios\n/feed  alimentar ahora\n/api/state  estado JSON',35,WHITE,False,680,22)
text(d,(1040,700),'El teléfono y el ESP32\ncomparten la red Wi-Fi.',31,MUTED,True,650,14)
save(im,6)

# 7 Web mockup
im,d=base('Interfaz web del alimentador','Demostración',7)
# browser frame
rounded(d,(180,220,1740,900),'#e8eef2',CYAN,22,3)
d.rectangle((180,220,1740,290), fill='#d3e0e8')
for x,c in [(220,RED),(260,ORANGE),(300,GREEN)]: d.ellipse((x,250,x+18,268), fill=c)
text(d,(390,245),'Alimentador automático',27,'#193043',True)
rounded(d,(260,350,880,790),'white','#b9cbd4',18,2)
text(d,(310,390),'Estado',33,'#164e63',True)
text(d,(310,465),'Hora     08:42\nNivel     76%\nWi-Fi     conectado',28,'#193043',False,500,16)
rounded(d,(980,350,1660,790),'white','#b9cbd4',18,2)
text(d,(1030,390),'Horarios y dosis',33,'#164e63',True)
text(d,(1030,470),'Horario 1    08 : 00    50 g\nHorario 2    20 : 00    50 g',28,'#193043',False,570,18)
rounded(d,(1030,650,1400,720),CYAN,None,14)
text(d,(1090,668),'Alimentar ahora',24,BG,True)
save(im,7)

# 8 Tests
im,d=base('Pruebas realizadas','Validación',8)
items=[('ARRANQUE','Sistema listo',GREEN),('BOTÓN','Servo + dosis local',CYAN),('NIVEL BAJO','LED rojo + buzzer',RED),('WEB','Horarios + alimentación',ORANGE),('AUTOMÁTICO','RTC + servo',GREEN)]
for i,(a,b,c) in enumerate(items):
    y=230+i*130
    d.ellipse((180,y+8,230,y+58), fill=c)
    text(d,(275,y),a,29,c,True)
    text(d,(720,y),b,31,WHITE,False)
text(d,(170,900),'La simulación permite validar el comportamiento antes del prototipo físico.',31,WHITE,True)
save(im,8)

# 9 Closing
im,d=base('Conclusiones y mejoras','Cierre',9)
rounded(d,(100,245,900,830),PANEL)
text(d,(155,300),'Lo que logramos',35,GREEN,True)
text(d,(155,390),'• Automatizar horarios\n• Controlar dosis\n• Detectar nivel bajo\n• Alimentar manualmente\n• Controlar desde la web\n• Integrar ESP32 + sensores + actuadores',31,WHITE,False,650,18)
rounded(d,(1020,245,1820,830),PANEL2,ORANGE,24,3)
text(d,(1070,300),'Próximos pasos',35,ORANGE,True)
text(d,(1070,390),'• Celda de carga\n• Notificaciones\n• Historial\n• Autenticación\n• Prototipo físico',31,WHITE,False,620,18)
text(d,(100,925),'Muchas gracias por su atención.',34,CYAN,True)
save(im,9)

print(f'Generated {len(list(SLIDES.glob("*.png")))} slides in {SLIDES}')
