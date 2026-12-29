##############################################################################
#
#  PROJEKT:   GeoBounce 1.0.3 fuer FreeGEOS
#  DATEI:     geobounc.gp  -  Geode-Parameter fuer den GLUE-Linker
#
##############################################################################

name     geobounc.app
longname "GeoBounce"

# Kennung GBNC mit eigener Hersteller-ID 16506 (Programm und Icon)
tokenchars "GBNC"
tokenid    16506

type   appl, process, single
class  GBProcessClass
appobj GBApp

heapspace 3000
stack     4000

library geos
library ui
library ansic
library sound

resource AppResource  ui-object
resource Interface    ui-object
# Spielfeld und Anzeige laufen im UI-Thread; der Prozess-Thread spielt
# die Klaenge.
resource Content      ui-object
resource ICONRESOURCE ui-object
resource StringsUI    lmem read-only shared
resource LevelData    lmem read-only shared
resource DrawCode     code read-only shared
resource LogicCode    code read-only shared

export GBContentClass
export GBFieldClass
export GBHudClass
