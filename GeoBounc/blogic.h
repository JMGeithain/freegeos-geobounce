/***********************************************************************
 *
 *  PROJEKT:   GeoBounce 1.0.3 fuer FreeGEOS
 *  DATEI:     blogic.h  -  Spiellogik (reines C, ohne GEOS-Aufrufe)
 *
 *  Wird von geobounce.goc eingebunden und vom Pruefstand (test/) mit
 *  gcc uebersetzt. Alle Masse in Punkten, Ball und Geschwindigkeit in
 *  1/16 Punkt; ein Schritt = ein Tick (1/60 s).
 *
 *  SPDX-License-Identifier: Apache-2.0
 *  2026 (c) Johannes Moeller, Syhra
 *
 ***********************************************************************/

/* Lesehilfe: Die Oberflaeche (geobounc.goc) laedt ein Level mit
 * LoadLevel, ruft je Tick StepBall mit den Tasten-Bits und liest
 * danach Ballage, Kamera und die dirty-Liste zum Neuzeichnen.
 * Die EV_*-Bits des Schritts steuern Klang und Anzeige. Alles
 * andere hier ist Hilfsarbeit: Kacheltests, Kamera, Beruehrung.
 * Es gibt keine Gleitkomma-Rechnung; Ballage und Geschwindigkeit
 * sind Festkomma mit 4 Bit Bruch (FX = 16), damit die Physik auf
 * der Zielhardware ohne Coprozessor gleich laeuft wie im Test. */
#define TILE        24
#define FX          16          /* Festkomma: 1/16 Punkt */
#define BALL_R      10
#define MAX_COLS    128
#define MAX_ROWS    24
#define MAX_ENEMY   16
#define MAX_DIRTY   8
#define VIEW_W      480         /* sichtbares Spielfeld */
#define VIEW_H      288
#define WORLD_W     (MAX_COLS * TILE)
#define WORLD_H     (MAX_ROWS * TILE)

/* TILE = 24 Punkte je Kachel, Sichtfeld 480 x 288 Punkte, also
 * 20 x 12 Kacheln. Die Karte darf groesser sein (bis 128 x 24),
 * die Kamera zeigt einen Ausschnitt. BALL_R = 10: Der Ball ist
 * mit 20 Punkten Durchmesser etwas kleiner als eine Kachel und
 * passt so durch ein Kachel hohe Gaenge. MAX_DIRTY begrenzt die
 * Liste geaenderter Kacheln; mehr als ein paar Ringe/Kristalle
 * aendern sich in einem Tick nicht. Woher die Masse stammen,
 * ist nicht vermerkt; sie passen zum Fenster der Oberflaeche. */
/* Kacheln */
#define T_EMPTY      0
#define T_BRICK      1
#define T_RING       2          /* Ring, noch einzusammeln */
#define T_RING_DONE  3          /* durchsprungen */
#define T_SPIKE_UP   4          /* Dornen am Boden */
#define T_SPIKE_DOWN 5          /* Dornen an der Decke */
#define T_SPIKE_LEFT 6          /* Dornen zeigen nach links */
#define T_SPIKE_RIGHT 7
#define T_CRYSTAL    8          /* Kristall = Rueckkehrpunkt */
#define T_CRYSTAL_ON 9
#define T_LIFE       10         /* Extraball */
#define T_EXIT       11         /* Ausgang: zu, bis alle Ringe da sind */
#define T_SPRING     12         /* Sprungfeder */

/* Die Kachelnummern stehen so auch in gMap; T_RING_DONE und
 * T_CRYSTAL_ON sind die schon benutzten Zustaende, damit die
 * Oberflaeche sie anders malen kann und Interact sie nicht
 * doppelt zaehlt. Dornen gibt es in vier Richtungen, weil die
 * gefaehrliche Haelfte der Kachel von der Richtung abhaengt. */
/* Eingabe */
#define IN_LEFT     1
#define IN_RIGHT    2
#define IN_JUMP     4

/* Eingabe als Bits, damit links+rechts+sprung gleichzeitig
 * ankommen koennen; StepBall entscheidet die Reihenfolge. */
/* Ereignisse eines Schritts (fuer Klang und Zeichnen) */
#define EV_JUMP     0x0001
#define EV_RING     0x0002
#define EV_LIFE     0x0004
#define EV_CHECK    0x0008
#define EV_DIE      0x0010
#define EV_DONE     0x0020
#define EV_OPEN     0x0040
#define EV_SPRING   0x0080
#define EV_BUMP     0x0100
#define EV_SCORE    0x0200

/* Ereignisse als Bits, weil in einem Tick mehreres passieren
 * kann (Ring und Ausgang offen, Tod und Punkt). EV_SCORE sagt
 * der Oberflaeche nur: Punkteanzeige neu malen. */
/* Physik (1/16 Punkt je Tick) */
#define GRAV        7           /* 0,44 Punkte/Tick^2 */
#define JUMP_V      118         /* Sprunghoehe gut 62 Punkte (2,5 Kacheln) */
#define SPRING_V    170         /* Feder: gut 5 Kacheln */
#define MAX_FALL    160         /* 10 Punkte/Tick: kein Durchrutschen */
#define ACC_GROUND  5
#define ACC_AIR     4
#define MAX_VX      52          /* 3,25 Punkte/Tick */
#define FRIC_GROUND 4
#define FRIC_AIR    1
#define BOUNCE_MIN  64          /* ab hier springt der Ball beim Aufprall */
#define GROUND_GRACE 4          /* so viele Ticks nach dem Aufsetzen springbar */

/* Die Physikwerte sind aufeinander abgestimmt: JUMP_V gegen GRAV
 * ergibt gut 62 Punkte Sprunghoehe, SPRING_V gut fuenf Kacheln.
 * MAX_FALL = 10 Punkte/Tick bleibt unter der Kachelgroesse,
 * damit der Ball nicht durch einen ein Kachel dicken Boden
 * rutscht, bevor BoxSolid ihn sieht. Beschleunigung und Reibung
 * sind am Boden staerker als in der Luft (direkteres Lenken,
 * schnelleres Anhalten). BOUNCE_MIN trennt Landen von Abprallen,
 * GROUND_GRACE gibt wenige Ticks Nachsicht beim Absprung, damit
 * ein Sprung kurz nach dem Aufsetzen noch zaehlt. Die genauen
 * Zahlen sind Spielgefuehl-Erfahrungswerte ohne vermerkte
 * Herleitung; geprueft werden sie im Pruefstand (test/solve.c). */
typedef struct {
    sword  x, y;                /* Mitte in Punkten */
    sbyte  dx, dy;
} Enemy;

#ifdef __GEOS__
/* Eine Stachelkugel: Mitte in Punkten (kein Festkomma, sie
 * bewegt sich genau einen Punkt je Tick) und Richtung dx/dy,
 * von der immer nur eine Komponente ungleich null ist (H oder V
 * im Leveltext). */
#pragma code_seg("LogicCode")
#endif

/* Unter GEOS kommt die Logik in ein eigenes Codesegment
 * (LogicCode), damit das Hauptsegment der Oberflaeche klein
 * bleibt; im Host-Test gibt es das Pragma nicht. */
static byte   gMap[MAX_ROWS][MAX_COLS];
static word   gCols, gRows;
static sdword bx, by;           /* Ballmitte in 1/16 Punkt */
static sword  bvx, bvy;
static byte   bAir;             /* Ticks seit dem letzten Bodenkontakt */
static sword  respX, respY;     /* Rueckkehrpunkt (Mitte, Punkte) */
static word   ringsLeft, ringsTotal;
static dword  gScore;
static byte   gLives;
static Enemy  en[MAX_ENEMY];
static word   nEnemy;
static sword  camX, camY;       /* linke obere Ecke des Ausschnitts */

/* geaenderte Kacheln seit dem letzten Zeichnen */
static byte   dirtyC[MAX_DIRTY], dirtyR[MAX_DIRTY];
static word   nDirty;

/* Spielzustand: gMap ist die ganze Karte, gCols/gRows der davon
 * benutzte Teil. bx/by sind die Ballmitte in 1/16 Punkt, bvx/bvy
 * die Geschwindigkeit in 1/16 Punkt je Tick. bAir zaehlt die
 * Ticks seit dem letzten Bodenkontakt und entscheidet ueber
 * GROUND_GRACE, ob noch gesprungen werden darf. respX/respY ist
 * der Rueckkehrpunkt (Start oder letzter Kristall), ringsLeft
 * oeffnet bei null den Ausgang. camX/camY ist die linke obere
 * Ecke des sichtbaren Ausschnitts in Punkten. */
#define BALL_PX(v)  ((sword) ((v) >> 4))

/* Kachel zu einer Punktlage, auch links/oberhalb der Karte richtig */
static sword
TileOf(sword p)
{
    return (p < 0) ? -1 - (sword) ((-1 - p) / TILE) : p / TILE;
}

static void
/* BALL_PX rechnet Festkomma in ganze Punkte um (Schieben statt
 * Teilen; bei negativen Werten rundet es nach unten, was fuer
 * die Kachelzuordnung in TileOf gesondert behandelt wird). */
MarkDirty(word c, word r)
{
    if (nDirty < MAX_DIRTY) {
        dirtyC[nDirty] = (byte) c;
        dirtyR[nDirty] = (byte) r;
        nDirty++;
    }
}

static Boolean
/* MarkDirty merkt eine geaenderte Kachel fuer das Teil-
 * Neuzeichnen. Ist die Liste voll, wird der Eintrag verworfen;
 * die Oberflaeche malt dann hoechstens eine Kachel zu spaet neu,
 * der Spielzustand bleibt richtig. */
TileSolid(sword c, sword r)
{
    byte t;

    if (c < 0 || c >= (sword) gCols) return TRUE;       /* Seitenwaende */
    if (r < 0) return TRUE;                             /* Decke */
    if (r >= (sword) gRows) return FALSE;               /* unten: Absturz */
    t = gMap[r][c];
    return (t == T_BRICK || t == T_SPRING || (t == T_EXIT && ringsLeft));
}

/* Rechteck (Punkte, einschliesslich) trifft eine feste Kachel? */
static Boolean
BoxSolid(sword l, sword t, sword r, sword b)
{
    sword c0, c1, r0, r1, c, rr;

    c0 = TileOf(l);
    c1 = TileOf(r);
    r0 = TileOf(t);
    r1 = TileOf(b);
    for (rr = r0; rr <= r1; rr++) {
        for (c = c0; c <= c1; c++) {
            if (TileSolid(c, rr)) return TRUE;
        }
    }
    return FALSE;
}

static Boolean
/* TileSolid entscheidet, was den Ball aufhaelt: Ziegel und
 * Sprungfeder immer, der Ausgang nur, solange noch Ringe fehlen
 * (geschlossene Tuer). Links/rechts und oben ist die Welt zu,
 * unten offen - dort ist der Absturz der Fehler, kein Boden.
 * BoxSolid prueft alle Kacheln unter einem Rechteck; der Ball
 * wird als Rechteck behandelt, nicht als Kreis, was an Ecken
 * etwas grosszuegiger ist, dafuer einfach und vorhersehbar. */
SpringBelow(sword l, sword r, sword b)
{
    sword c, rr = TileOf(b + 1);

    if (rr < 0 || rr >= (sword) gRows) return FALSE;
    for (c = TileOf(l); c <= TileOf(r); c++) {
        if (c >= 0 && c < (sword) gCols && gMap[rr][c] == T_SPRING) return TRUE;
    }
    return FALSE;
}

/* Ball an einen Punkt setzen (Mitte), stillstehend */
static void
PlaceBall(sword x, sword y)
{
    bx = (sdword) x << 4;
    by = (sdword) y << 4;
    bvx = 0;
    bvy = 0;
    bAir = 0;
}

static void
/* SpringBelow sucht eine Feder in der Zeile direkt unter dem
 * Ball. Getrennt von BoxSolid, weil die Feder zwar fest ist
 * (TileSolid), beim Aufsetzen aber nicht landen, sondern
 * wegschleudern soll; StepBall fragt sie erst im Landefall. */
CenterCamera(void)
{
    sword maxX = (sword) (gCols * TILE) - VIEW_W;
    sword maxY = (sword) (gRows * TILE) - VIEW_H;

    camX = BALL_PX(bx) - VIEW_W / 2;
    camY = BALL_PX(by) - VIEW_H / 2;
    if (camX > maxX) camX = maxX;
    if (camY > maxY) camY = maxY;
    if (camX < 0) camX = 0;
    if (camY < 0) camY = 0;
}

/* Ausschnitt nachfuehren: Ball bleibt im mittleren Bereich */
static void
FollowCamera(void)
{
    sword x = BALL_PX(bx), y = BALL_PX(by);
    sword maxX = (sword) (gCols * TILE) - VIEW_W;
    sword maxY = (sword) (gRows * TILE) - VIEW_H;

    if (x - camX > VIEW_W / 2 + 40) camX = x - (VIEW_W / 2 + 40);
    if (x - camX < VIEW_W / 2 - 40) camX = x - (VIEW_W / 2 - 40);
    if (y - camY > VIEW_H / 2 + 36) camY = y - (VIEW_H / 2 + 36);
    if (y - camY < VIEW_H / 2 - 48) camY = y - (VIEW_H / 2 - 48);
    if (camX > maxX) camX = maxX;
    if (camY > maxY) camY = maxY;
    if (camX < 0) camX = 0;
    if (camY < 0) camY = 0;
}

/*
 * Level aus Text laden: Zeilen durch '|' getrennt.
 *   #  Ziegel          O  Ring             S  Start
 *   ^  Dornen unten    v  Dornen oben      <  >  Dornen seitlich
 *   C  Kristall        L  Extraball        E  Ausgang
 *   J  Sprungfeder     H  Stachelkugel waagerecht, V senkrecht
 *   alles andere: Luft
 * Liefert FALSE bei fehlerhaftem Level (kein Start, zu gross).
 */
static Boolean
/* CenterCamera setzt den Ausschnitt beim Levelstart und nach
 * dem Rueckkehren mittig auf den Ball, an den Kartenraendern
 * begrenzt. FollowCamera dagegen laesst den Ball in einem
 * mittleren Fenster laufen und schiebt erst nach, wenn er es
 * verlaesst (40 Punkte seitlich, 36/48 senkrecht; die senkrechte
 * Asymmetrie gibt mehr Blick nach unten beim Fallen). So steht
 * das Bild bei kleinen Bewegungen still. Die Randwerte sind
 * Erfahrungswerte. maxX/maxY koennen negativ werden, wenn die
 * Karte kleiner als das Sichtfeld ist; LoadLevel lehnt solche
 * Level ab, darum reicht die Begrenzung auf >= 0 danach. */
LoadLevel(const char *s)
{
    word    c = 0, r = 0, i;
    Boolean haveStart = FALSE;
    byte    t;

    for (r = 0; r < MAX_ROWS; r++) {
        for (c = 0; c < MAX_COLS; c++) gMap[r][c] = T_EMPTY;
    }
    gCols = 0;
    gRows = 0;
    nEnemy = 0;
    ringsTotal = 0;
    nDirty = 0;
    c = 0;
    r = 0;
    for (;; s++) {
        if (*s == '|' || *s == 0) {
            if (c > gCols) gCols = c;
            if (c) r++;
            c = 0;
            if (*s == 0) break;
            if (r >= MAX_ROWS) return FALSE;
            continue;
        }
        if (c >= MAX_COLS) return FALSE;
        switch (*s) {
        case '#': t = T_BRICK; break;
        case 'O': t = T_RING; ringsTotal++; break;
        case '^': t = T_SPIKE_UP; break;
        case 'v': t = T_SPIKE_DOWN; break;
        case '<': t = T_SPIKE_LEFT; break;
        case '>': t = T_SPIKE_RIGHT; break;
        case 'C': t = T_CRYSTAL; break;
        case 'L': t = T_LIFE; break;
        case 'E': t = T_EXIT; break;
        case 'J': t = T_SPRING; break;
        case 'S':
            t = T_EMPTY;
            respX = (sword) (c * TILE + TILE / 2);
            respY = (sword) (r * TILE + TILE - BALL_R);
            haveStart = TRUE;
            break;
        case 'H':
        case 'V':
            t = T_EMPTY;
            if (nEnemy < MAX_ENEMY) {
                i = nEnemy++;
                en[i].x = (sword) (c * TILE + TILE / 2);
                en[i].y = (sword) (r * TILE + TILE / 2);
                en[i].dx = (*s == 'H') ? 1 : 0;
                en[i].dy = (*s == 'V') ? 1 : 0;
            }
            break;
        default: t = T_EMPTY; break;
        }
        gMap[r][c] = t;
        c++;
    }
    gRows = r;
    ringsLeft = ringsTotal;
    if (!haveStart || gRows < VIEW_H / TILE || gCols < VIEW_W / TILE) return FALSE;
    PlaceBall(respX, respY);
    CenterCamera();
    return TRUE;
}

/* Stachelkugeln: 1 Punkt je Tick, kehren an festen Kacheln um */
static void
/* LoadLevel liest den Leveltext in einem Durchlauf: '|' beendet
 * eine Zeile, gCols waechst auf die laengste Zeile, kurze Zeilen
 * bleiben Luft (gMap ist vorher geleert). Start (S) und
 * Stachelkugeln (H/V) werden keine Kacheln, sondern respX/respY
 * bzw. en[]-Eintraege; der Start steht mit den Fuessen auf der
 * Unterkante seiner Kachel. Ringe werden mitgezaehlt, damit
 * ringsLeft und der Ausgang stimmen. Abgelehnt wird, was zu
 * gross ist, keinen Start hat oder kleiner als das Sichtfeld
 * ist (die Kamera koennte sonst nicht begrenzt werden). Mehr
 * als MAX_ENEMY Kugeln werden still weggelassen. */
MoveEnemies(void)
{
    word   i;
    Enemy *e;
    sword  nx, ny;

    for (i = 0; i < nEnemy; i++) {
        e = &en[i];
        nx = e->x + e->dx;
        ny = e->y + e->dy;
        if (BoxSolid(nx - 11, ny - 11, nx + 10, ny + 10)) {
            e->dx = -e->dx;
            e->dy = -e->dy;
        } else {
            e->x = nx;
            e->y = ny;
        }
    }
}

/* trifft Rechteck a das Rechteck b? (einschliesslich) */
#define OVERLAP(l, t, r, b, L, T, R, B) \
    ((l) <= (R) && (r) >= (L) && (t) <= (B) && (b) >= (T))

/* Beruehrungen mit Dornen, Ringen usw. pruefen */
static word
/* MoveEnemies: Jede Kugel versucht einen Schritt; trifft ihr
 * Rechteck (22 x 22 um die Mitte) etwas Festes, kehrt sie um,
 * statt in die Wand zu laufen. Geprueft wird vor dem Setzen,
 * darum bleibt sie immer in freiem Raum. */
Interact(void)
{
    sword  x = BALL_PX(bx), y = BALL_PX(by);
    sword  l = x - BALL_R + 2, r = x + BALL_R - 3;
    sword  t = y - BALL_R + 2, b = y + BALL_R - 3;
    sword  c, rr, tx, ty, dx, dy;
    word   ev = 0, i;
    byte   k;

    if (y - BALL_R > (sword) (gRows * TILE)) return EV_DIE;     /* Absturz */

    for (rr = TileOf(t); rr <= TileOf(b); rr++) {
        if (rr < 0 || rr >= (sword) gRows) continue;
        for (c = TileOf(l); c <= TileOf(r); c++) {
            if (c < 0 || c >= (sword) gCols) continue;
            k = gMap[rr][c];
            tx = c * TILE;
            ty = rr * TILE;
            switch (k) {
            case T_SPIKE_UP:
                if (OVERLAP(l, t, r, b, tx + 3, ty + 11, tx + 20, ty + 23)) ev |= EV_DIE;
                break;
            case T_SPIKE_DOWN:
                if (OVERLAP(l, t, r, b, tx + 3, ty, tx + 20, ty + 12)) ev |= EV_DIE;
                break;
            case T_SPIKE_LEFT:
                if (OVERLAP(l, t, r, b, tx, ty + 3, tx + 12, ty + 20)) ev |= EV_DIE;
                break;
            case T_SPIKE_RIGHT:
                if (OVERLAP(l, t, r, b, tx + 11, ty + 3, tx + 23, ty + 20)) ev |= EV_DIE;
                break;
            case T_RING:
                dx = x - (tx + TILE / 2);
                dy = y - (ty + TILE / 2);
                if (dx >= -9 && dx <= 9 && dy >= -13 && dy <= 13) {
                    gMap[rr][c] = T_RING_DONE;
                    MarkDirty(c, rr);
                    gScore += 500;
                    ev |= EV_RING | EV_SCORE;
                    if (ringsLeft && --ringsLeft == 0) ev |= EV_OPEN;
                }
                break;
            case T_CRYSTAL:
                gMap[rr][c] = T_CRYSTAL_ON;
                MarkDirty(c, rr);
                /* alter Kristall bleibt an, der neue gilt */
                respX = tx + TILE / 2;
                respY = ty + TILE - BALL_R;
                gScore += 500;
                ev |= EV_CHECK | EV_SCORE;
                break;
            case T_LIFE:
                gMap[rr][c] = T_EMPTY;
                MarkDirty(c, rr);
                if (gLives < 9) gLives++;
                gScore += 1000;
                ev |= EV_LIFE | EV_SCORE;
                break;
            case T_EXIT:
                if (!ringsLeft) {
                    dx = x - (tx + TILE / 2);
                    if (dx >= -8 && dx <= 8) ev |= EV_DONE;
                }
                break;
            }
        }
    }
    for (i = 0; i < nEnemy; i++) {
        dx = x - en[i].x;
        dy = y - en[i].y;
        if ((sdword) dx * dx + (sdword) dy * dy < (sdword) (BALL_R + 8) * (BALL_R + 8)) {
            ev |= EV_DIE;
        }
    }
    if (ev & EV_DONE) gScore += 5000;
    return ev;
}

/* Ein Tick Physik. Liefert EV_...-Bits. */
static word
/* Interact prueft nach der Bewegung, was der Ball beruehrt.
 * Sein Rechteck ist um 2-3 Punkte kleiner als der Ball, damit
 * blosses Streifen nicht toetet oder sammelt. Dornen toeten nur
 * in ihrer gefaehrlichen Kachelhaelfte (die OVERLAP-Rechtecke),
 * Ringe zaehlen in einem Fenster um die Kachelmitte, der
 * Kristall setzt den Rueckkehrpunkt neu, der Ausgang zaehlt nur
 * bei allen Ringen und nahe der Mitte. Stachelkugeln toeten im
 * Kreisabstand (quadriert verglichen, ohne Wurzel). Punkte:
 * Ring und Kristall 500, Extraball 1000, Levelende 5000 - reine
 * Zaehlwerte der Anzeige. EV_DONE wird erst am Ende bepunktet,
 * damit ein gleichzeitiger Tod den Bonus nicht doppelt gibt. */
StepBall(word input)
{
    word   ev = 0;
    sdword nx, ny;
    sword  l, t, r, b, c;
    Boolean ground = (bAir <= GROUND_GRACE);

    /* Reihenfolge eines Ticks: erst die Kugeln (damit Interact
     * ihre neue Lage sieht), dann Eingabe und Schwerkraft, dann
     * x- und y-Bewegung getrennt - getrennt, damit der Ball an
     * einer Wand entlangrutschen kann, statt zu kleben. Zuletzt
     * Interact an der endgueltigen Lage. ground wird vor der
     * Bewegung aus bAir bestimmt, also aus dem vorigen Tick. */
    MoveEnemies();

    /* waagerecht */
    if (input & IN_LEFT) {
        bvx -= ground ? ACC_GROUND : ACC_AIR;
        if (bvx < -MAX_VX) bvx = -MAX_VX;
    } else if (input & IN_RIGHT) {
        bvx += ground ? ACC_GROUND : ACC_AIR;
        if (bvx > MAX_VX) bvx = MAX_VX;
    } else {
        sword f = ground ? FRIC_GROUND : FRIC_AIR;
        if (bvx > f) bvx -= f;
        else if (bvx < -f) bvx += f;
        else bvx = 0;
    }

    /* Springen */
    if ((input & IN_JUMP) && ground && bvy >= -BOUNCE_MIN) {
        bvy = -JUMP_V;
        bAir = GROUND_GRACE + 1;
        ev |= EV_JUMP;
    }

    /* Schwerkraft */
    bvy += GRAV;
    if (bvy > MAX_FALL) bvy = MAX_FALL;
    if (bAir < 250) bAir++;

    /* Bewegung je Achse: neue Lage ausrechnen, Ballrechteck
     * dagegen pruefen, bei Treffer exakt an die Kachelkante
     * zuruecksetzen und Geschwindigkeit loeschen. So bleibt der
     * Ball nie in einer Wand stecken. EV_BUMP nur bei kraeftigem
     * Anstoss (ueber 24 = 1,5 Punkte/Tick), sonst gaebe es bei
     * jedem Anlehnen einen Ton. */
    /* x-Bewegung */
    nx = bx + bvx;
    l = (sword) (nx >> 4) - BALL_R;
    r = (sword) (nx >> 4) + BALL_R - 1;
    t = BALL_PX(by) - BALL_R;
    b = BALL_PX(by) + BALL_R - 1;
    if (bvx && BoxSolid(l, t, r, b)) {
        if (bvx > 0) {
            c = TileOf(r);
            nx = (sdword) (c * TILE - BALL_R) << 4;
        } else {
            c = TileOf(l);
            nx = (sdword) ((c + 1) * TILE + BALL_R) << 4;
        }
        if (bvx > 24 || bvx < -24) ev |= EV_BUMP;
        bvx = 0;
    }
    bx = nx;

    /* Senkrecht entscheidet die Richtung: fallend auf Boden
     * heisst landen (bAir = 0, Feder oder kleiner Abpraller mit
     * einem Drittel der Geschwindigkeit), steigend an Decke
     * heisst nur anhalten. Die Feder wird unter der Landezeile
     * gesucht, weil ihre Kachel selbst der Boden ist. */
    /* y-Bewegung */
    ny = by + bvy;
    l = BALL_PX(bx) - BALL_R;
    r = BALL_PX(bx) + BALL_R - 1;
    t = (sword) (ny >> 4) - BALL_R;
    b = (sword) (ny >> 4) + BALL_R - 1;
    if (bvy && BoxSolid(l, t, r, b)) {
        if (bvy > 0) {
            c = TileOf(b);                      /* Zeile des Bodens */
            ny = (sdword) (c * TILE - BALL_R) << 4;
            bAir = 0;
            if (SpringBelow(l, r, c * TILE - 1)) {
                bvy = -SPRING_V;
                bAir = GROUND_GRACE + 1;
                ev |= EV_SPRING;
            } else if (bvy > BOUNCE_MIN) {
                bvy = -(bvy / 3);               /* kleiner Hupfer */
                ev |= EV_BUMP;
            } else {
                bvy = 0;
            }
        } else {
            c = TileOf(t);
            ny = (sdword) ((c + 1) * TILE + BALL_R) << 4;
            bvy = 0;
        }
    }
    by = ny;

    ev |= Interact();
    return ev;
}

#ifdef __GEOS__
#pragma code_seg()
#endif
