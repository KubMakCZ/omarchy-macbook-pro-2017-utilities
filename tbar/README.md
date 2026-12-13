# tbar: experimentální editor scén

![Editor Touch Baru s ukázkovou scénou a živým náhledem](screenshots/editor.png)

Qt aplikace pro přípravu vlastních rozložení Touch Baru na Omarchy. Základní
scéna a tlačítka byly ověřeny na MacBookPro14,2; další widgety jsou experimentální.
Samotná aplikace neinstaluje ovladač, T1Bridge ani
[omarchy-glance](https://github.com/andersryanc/omarchy-macbook-touchbar-custom);
ty popisuje [instalace](../docs/INSTALL.md). Starší firmwareový režim bez
vlastního rendereru její vlastní tlačítka nepodporuje.

Obsah: [příprava](#příprava-a-spuštění) · [použití](#použití) ·
[formát scény](#formát-scény-json) · [náhled a zálohy](#náhled-zálohy-a-obnovení) ·
[CLI](#cli-pro-lidi-a-ai-nástroje) · [omezení](#omezení-a-další-vývoj)

## Příprava a spuštění

Z adresáře `tbar`:

```bash
bash bin/build
./build/tbar
```

Je potřeba qmake6, make, C++ kompilátor a Qt 6 včetně Qt Quick Controls.
Pro případnou lokální instalaci do nabídky aplikací je připravený Arch balíček:
`bash bin/install` zavolá `makepkg -fsi` a může požádat o instalaci závislostí
a heslo. Nainstaluje také hook `tbar-theme-sync` pro změnu tématu, pokud ještě
neexistuje. Při instalaci samotného balíčku jej lze přidat příkazem
`omarchy hook install theme-set /usr/share/tbar/tbar-theme-sync`; před spuštěním
zkontroluj, že stejnojmenný hook ještě neexistuje (příkaz jej přepisuje).

Editor je pod [licencí MIT](../LICENSE); balíček ji instaluje do
`/usr/share/licenses/tbar/`.

## Použití

Okno má nahoře živý náhled lišty ve dvou řádcích (levá a pravá polovina) a pod
ním tři části:

- **Rozložení** vlevo: seznam scén. Tlačítka pod ním scénu přidají, zkopírují,
  posunou v pořadí a smažou. Tečka označuje scénu, která je právě na panelu,
  ikona okna scénu s pravidlem pro aplikace.
- **Položky** uprostřed: obsah vybrané scény. „Přidat položku“ otevře dialog
  s výběrem druhu; u položky jsou „Upravit“, šipky pro pořadí a odebrání.
- **Vlastnosti** vpravo ve třech záložkách: „Rozložení“ (název, aplikace,
  společný pruh), „Vzhled“ a „Pruh“.

Změny se ukládají samy, žádné tlačítko „Uložit“ není. Na Touch Bar se dostanou
až tlačítkem „Použít na Touch Bar“; do té doby je ukazuje jen náhled. Vzhled
se mění pro všechny scény, se zaškrtnutým „Jen toto rozložení“ jen pro
vybranou. Okno potřebuje nejméně 900 × 600 bodů.


Vyber nebo vytvoř scénu, přidej příkazy či stavy a případně změň jejich
pořadí. Každá scéna podporuje nejvýše 12 položek. „Použít na Touch Bar“ zapíše
nastavení pro renderer; samotný výběr scény ji na Touch Bar neaplikuje. Na
horní vrstvě exportu je přidané `Esc`, na vrstvě Fn `Esc` a F1–F12; jejich
skutečné fungování závisí na ovladači, rendereru a hardwaru.

### Příkazy a stavy

Příkaz může být například `omarchy menu keybindings`,
`omarchy menu toggle appearance.theme`, `omarchy agent` nebo
`omarchy system lock`. `omarchy agent` otevře výchozího agenta Omarchy,
kterým nemusí být na jiném počítači Copilot. Příkazy se spouštějí pod tvým
účtem v `/bin/sh`: přidávej jen ty, kterým důvěřuješ.

Stav internetu potřebuje NetworkManager a `nmcli`, teplota čte senzor
`coretemp` a stav aplikace používá `pgrep -x` a přesný název procesu
(nejvýše 15 znaků). Neznámý stav se zobrazuje jako `?`. Stavové texty se
mohou zobrazovat i při zamčené obrazovce. Spouštění příkazů se pokouší
zamčení ověřit dvěma dotazy a při chybě příkaz odmítá, ale mezi kontrolou
a spuštěním existuje časové okno: **nejde o bezpečnostní záruku**.

### Hodiny, plochy a výstup příkazu

„Přidat položku“ s druhem „Hodiny nebo text“ vloží hodiny, přehled ploch Hyprlandu (aktivní je v hranatých
závorkách, vyžaduje `jq`) nebo první řádek výstupu vlastního příkazu,
obnovovaný po zadaném počtu sekund. Tyto položky spouští renderer sám
a opakovaně, **i při zamčené obrazovce**, a jejich text je na panelu vidět:
nedávej do nich nic citlivého ani příkazy, které něco mění. Přepnutí plochy
dotykem zatím není.

### Ukázkové scény a grafy

„Přidat ukázky“ vytvoří chybějící scény `Work`, `Monitor` a `IT Demo`, aniž
by přepsalo existující scény se stejným názvem nebo změnilo aktuální výběr.
`Work` nabízí zkratky a baterii, `Monitor` živé grafy CPU, RAM, sítě a disku
a stav baterie. `IT Demo` kombinuje zkratky s grafy CPU, RAM, sítě a baterií.
Živé widgety lze přidávat také jednotlivě. Grafy reagují na skutečnou zátěž;
dostupnost údajů závisí na hardwaru a rendereru.

### Ovládání hlasitosti, jasu a médií

„Přidat položku“ s druhem „Ovládací tlačítka“ vloží hotovou skupinu tlačítek: hlasitost (ztlumit, −, +),
jas displeje (−, +), podsvícení klávesnice (−, +), přehrávač médií nebo
mikrofon. Tlačítka − a + se při podržení opakují. **Posuvník jako v macOS
renderer neumí**; jde o tlačítka. Skupina se počítá jako jedna položka scény,
i když na panelu zabere dvě až čtyři tlačítka; šířka platí pro každé z nich.
Tato tlačítka volají příkazy Omarchy přímo z rendereru, takže fungují i při
zamčené obrazovce.

### Přepínání scén na Touch Baru

„Přidat položku“ s druhem „Přepínač rozložení“ vloží tlačítko, které přepne na vybranou scénu
nebo na další scénu v pořadí. Totéž udělá `tbar next`, který lze dát na
klávesovou zkratku. Přepínání funguje až poté, co jednu scénu použiješ
tlačítkem „Použít na Touch Bar“; nevytváří další zálohy a odmítne běžet, pokud
konfiguraci rendereru mezitím změnil někdo jiný. `Esc` je v každé scéně, ale
**tlačítko pro návrat si do cílové scény přidej sám**, jinak se zpět dostaneš
jen z editoru nebo příkazem `tbar next`.

### Automatická scéna podle aplikace

Do pole „Zobrazit pro aplikace“ napiš třídy oken oddělené čárkou, například
`firefox, code`. Třídu aktivního okna vypíše `hyprctl activewindow`. Když
běží služba, scéna se použije po přepnutí do dané aplikace a po odchodu se
vrátí scéna, kterou jsi naposledy zvolil ručně:

```bash
systemctl --user enable --now tbar-watch.service
```

Vypnutí: `systemctl --user disable --now tbar-watch.service`. Služba reaguje
jen na změnu aplikace, takže ručně přepnutá scéna vydrží, dokud nepřejdeš
jinam. Vyžaduje Hyprland.

Tlačítka scény mohou posílat klávesové zkratky aktivnímu oknu pomocí `wtype`,
například `wtype -M ctrl t -m ctrl` pro nový panel prohlížeče nebo
`wtype -M alt -k Left -m alt` pro krok zpět.

### Spořič a obrázek na pozadí (experimentální)

![Sedm stylů spořiče Touch Baru: matrix, scanner, waves, stars, equalizer, plasma a pong](screenshots/screensaver.gif)

Ukázka je složená z náhledů rendereru (zmenšeno na polovinu), shora styly
`matrix`, `scanner`, `waves`, `stars`, `equalizer`, `plasma` a `pong`.

Volby „Spořič po (s)“ a „Pozadí lišty“ na záložce „Vzhled“ zapisují do scény volby `screensaver`
(sekundy nečinnosti, 0 = vypnuto), `screensaverStyle` (`matrix` běžící znaky,
`text` plovoucí nápis, `image` plovoucí obrázek; editor nabízí i `scanner`,
`waves`, `stars`, `equalizer`, `plasma` a `pong` a formát přijme jakýkoli název
stylu malými písmeny, neznámý styl renderer vykreslí jako `matrix`),
`screensaverText`,
`screensaverImage` a `backgroundImage` (absolutní cesty k souborům `.png`).
Barva spořiče se bere z barev scény a mění se s tématem.

Skupina „Tlačítka“ na záložce „Vzhled“ nastavuje `keyRadius` (0–26 bodů, 0 = hranatá),
`keyOpacity` (krytí tlačítek 10–100 %), `keyBorder` (obrys 0–3 body),
`keyShadow` (stín 0–4 body; stisknuté tlačítko na něj klesne) a
`backgroundStyle` (animace pod tlačítky, stejné názvy jako styly spořiče). Animace pod tlačítky běží pořád,
kromě ztlumené lišty a spořiče, takže zatěžuje baterii víc než spořič.

**Původní renderer omarchy-glance tyto volby ignoruje.** Fungují jen
s rendererem, který je umí; takový zatím není veřejně dostupný, protože
upstream nemá licenci dovolující šířit upravenou verzi (viz
[ROADMAP.md](../ROADMAP.md)). Bez něj se nic nerozbije, jen se spořič ani
pozadí nezobrazí.

### Umístění a šířky

U položky klikni na „Upravit“ a vyber levou, střední nebo pravou část a šířku;
u grafů navíc styl teček či sloupců, interval a u CPU teplotu. Druh „Mezera“
vloží prázdné místo s nastavitelnou šířkou. Escape zůstává vlevo. Renderer
umisťuje každou část nezávisle: pokud jsou příliš široké, mohou se překrýt;
zkontroluj výsledek v náhledu. Skutečné CSS `space-between`, `space-around`
a `space-evenly` renderer nepodporuje.

![Nastavení umístění a vzhledu grafu](screenshots/graph-settings.png)

### Barvy podle tématu

Nabídka „Barvy“ nastavuje barvy celé lišty včetně Esc, pro všechny scény
nebo jen pro vybranou (viz [společný vzhled](#společný-vzhled-a-pruh)). Styly berou barvy
z aktuálního tématu Omarchy, i vlastního:

| Styl (`theme`) | Lišta | Tlačítka | Text |
| --- | --- | --- | --- |
| vynecháno | černá | šedá | bílý |
| `auto` | černá | `lighter_background` | `foreground` |
| `tinted` | `background` | `selection` | `foreground` |
| `accent`, `magenta`, `blue`, `cyan`, `green`, `yellow`, `orange`, `red` | `darker_background` | zvolená barva tématu | `darker_background` |

Po použití scény hook při změně tématu bezpečně
aktualizuje barvy; nezasáhne do konfigurace změněné mimo editor. Když barvy
přepsat nemůže, pošle oznámení s důvodem (vyžaduje `notify-send`); nejčastěji
pomůže scénu znovu použít tlačítkem „Použít na Touch Bar“.

„Vlastní barva“ nastaví tlačítkům pevnou barvu `#rrggbb` (například fialová
`#cba6f7`) na černé liště; text je černý nebo bílý podle jasu barvy. Pevná
barva se s tématem nemění.

### Escape, ikony, písmo a ztlumení

Volby „Escape“, „Písmo“ a „Ztlumit po (s)“ na záložce „Vzhled“ mění: vlastní text nebo ikonu klávesy Esc
(dál posílá Escape), písmo lišty a dobu nečinnosti, po které lišta ztmavne na
čtvrtinu jasu (0 = nikdy). U tlačítka a přepínače rozložení jde v „Upravit“
zadat „Ikona místo textu“. Ikona je jeden znak z Nerd Fontu: tlačítko „…“
vedle pole otevře výběr asi šedesáti běžných ikon, jiný znak zkopíruj
z přehledu na [nerdfonts.com/cheat-sheet](https://www.nerdfonts.com/cheat-sheet).
U „Vlastní barvy“ jsou pod nabídkou barevné čtverečky pro rychlou volbu.
Obrázky PNG, různé barvy jednotlivých tlačítek a animace renderer neumí.
Vlastní barvu, Esc s ikonou a automatickou změnu barev po přepnutí skinu
uživatel potvrdil na panelu MacBookPro14,2 dne
2026-11-21 (`tbar 0.1.0-10`); ikony tlačítek, písmo a ztlumení prošly jen
testy a náhledem. Grafy používají
výchozí barvy tématu btop, které renderer průběžně sleduje. Automatická změna
barev tlačítek vyžaduje nainstalovaný hook, není vázaná na otevřený editor.

### Předvedení a klávesové zkratky

Pro ukázku v IT komunitě vyber `IT Demo`, potvrď „Použít na Touch Bar“ a ukaž,
jak se při práci mění grafy. Tlačítko `Keys` otevře přehled zkratek; výběr
jiné scény v editoru a její použití ukáže přizpůsobení. Než začneš nahrávat
nebo sdílet obrazovku, zkontroluj, zda neobsahuje osobní údaje.

| Zkratka | Akce |
| --- | --- |
| `?` | Nápověda |
| `Ctrl + Enter` | Potvrzení použití scény |
| `Esc` | Zavření dialogu |

## Společný vzhled a pruh

Vzhled lišty (barvy, Esc, písmo, ztlumení, spořič, pozadí, zaoblení, obrys,
stín, animace) se od verze `0.1.0-18` ukládá jednou pro všechny scény. Řádky
na záložce „Vzhled“ mění tento společný vzhled; se zaškrtnutým „Jen toto
rozložení“ se změna uloží jen vybrané scéně, která se tím od ostatních odliší.
„Použít tady společný vzhled“ na záložce „Rozložení“ odchylky scény zase zruší.

„Společný pruh“ je až čtveřice položek, které se zobrazí na pravém konci každé
scény, podobně jako ovládací pruh Touch Baru v macOS. Položku do něj přesuneš
z jejího dialogu „Upravit“, odebereš na záložce „Pruh“ a v jedné scéně ho
skryješ volbou „Zobrazit společný pruh“ na záložce „Rozložení“. Pruh se nepočítá do
limitu dvanácti položek; při přeplnění se pravá část může překrýt se střední.

```bash
tbar appearance show --json       # společný vzhled včetně pruhu
tbar appearance set vzhled.json --json   # nahradí ho, po záloze
```

Soubor se scénami má od této verze `"version": 2`. Starší soubor editor
převede při prvním uložení: co mají všechny scény stejné, přesune do
společného vzhledu, odlišnosti nechá u scén a původní soubor zazálohuje.
Výsledek na panelu se převodem nemění. **Starší verze editoru nový soubor
odmítne**; návrat k ní je možný jen obnovením zálohy.

## Formát scény (JSON)

Scény jsou v `~/.config/tbar/profiles.json` (respektuje se `XDG_CONFIG_HOME`).
Před ručními úpravami soubor zálohuj a zavři editor; příkazy z neznámých
zdrojů nespouštěj bez kontroly. Bezpečnější než ruční úprava je
[CLI](#cli-pro-lidi-a-ai-nástroje): `tbar validate` a `tbar import`.
Příklad položek scény (vynechaná `section` znamená `left`):

```json
{
  "name": "Demo",
  "theme": "auto",
  "buttons": [
    { "label": "Keys", "command": "omarchy menu keybindings", "section": "left", "width": 150 },
    { "kind": "spacer", "label": "Spacer", "command": "", "section": "center", "width": 40 },
    { "kind": "widget", "label": "CPU", "command": "cpu", "section": "right", "width": 100,
      "style": "bars", "interval": 1, "temperature": true }
  ]
}
```

Úplný soubor obsahuje `version`, `selected`, společný `appearance` a pole `profiles`.
Pole vzhledu uvedená ve scéně přepisují společný vzhled; prázdný text, `0`
nebo `"keyOpacity": 100` znamená „v této scéně nic“ a `"strip": false` skryje
společný pruh. Scéna má
nejvýše 12 položek; výchozí `Esc` a vrstvu Fn doplňuje editor. Přesnou
definici vypíše `tbar schema --json`.

| `kind` | Význam | `command` |
| --- | --- | --- |
| vynecháno nebo `button` | tlačítko | shellový příkaz |
| `widget` | živý graf | `cpu`, `memory`, `network`, `disk` nebo `battery` |
| `internet` | stav připojení | nepoužívá se |
| `temperature` | teplota ze senzoru `coretemp` | nepoužívá se |
| `process` | stav aplikace | přesný název procesu (1–15 znaků: písmena, číslice, `.`, `_`, `+`, `-`) |
| `spacer` | prázdné místo | prázdný |
| `text` | první řádek výstupu příkazu | shellový příkaz |
| `clock` | čas | nepoužívá se |
| `workspaces` | plochy Hyprlandu, aktivní v závorkách | nepoužívá se |
| `control` | skupina ovládacích tlačítek | `volume`, `brightness`, `keyboard`, `media` nebo `mic` |
| `scene` | přepnutí na scénu | název cílové scény |
| `scene-next` | přepnutí na další scénu | nepoužívá se |

Scéna může mít pole `apps`: nejvýše 8 tříd oken (písmena, číslice, `.`, `_`,
`+`, `-`), pro které se použije automaticky; velikost písmen nerozhoduje.

Další pole položky:

- `label`: popisek, nejvýše 16 znaků.
- `section`: `left` (výchozí), `center` nebo `right`.
- `width`: 10–500 px; u grafu jde o šířku samotného grafu, ne celé položky.
- `style`: `dots` nebo `bars`, jen pro grafy.
- `interval`: 1–60 sekund, jen pro grafy.
- `interval`: u položky `text` 1–3600 sekund (výchozí 5).
- `tap`: příkaz po dotyku, jen pro `text`; prochází kontrolou zámku jako tlačítka.
- `format`: vzor času pro `clock` podle strftime, výchozí `%H:%M`.
- `temperature`: `true` nebo `false`, jen pro graf `cpu`.
- `icon`: jeden znak (nejvýše 4 kódové jednotky) místo textu, jen pro
  `button`, `scene` a `scene-next`.

Další pole scény: `theme` (styl z tabulky výše nebo `#rrggbb`), `escLabel`
(1–16 znaků), `escIcon` (jeden znak, má přednost), `font` (název rodiny písma)
a `idleDim` (0–3600 sekund).

## Náhled, zálohy a obnovení

Živý náhled zobrazuje vybranou scénu i volitelnou vrstvu Fn bez jejího použití.
Obnovuje se přibližně po pěti sekundách pomocí `omarchy-glance preview`: údaje
jsou skutečné, ale historie grafů je krátká, protože se každý snímek vzorkuje
znovu. Stavové příkazy se při náhledu spouštějí; tlačítka náhledu nejsou aktivní.
V menším okně lze obsahem editoru posouvat; při úzkém okně i vodorovně.

Editor uchovává nejvýše 20 nejnovějších záloh scén a 20 záloh konfigurace
rendereru; starší při vytvoření nové maže. Zálohy původního stavu před prvním
použitím se to netýká. Když je rozložení na panelu změněné mimo editor nebo
chybí hook pro téma, okno to nahoře oznámí a `tbar doctor` vypíše podrobnosti.
Selhání přepnutí scény tlačítkem, podle aplikace nebo po změně tématu ohlásí
oznámení, nejvýše jednou za minutu.

Při prvním použití editor zaznamená původní konfiguraci rendereru v
`~/.config/tbar/original-renderer.json` a před každým přepsáním existujícího
`~/.config/omarchy-glance/touchbar.json` vytvoří další zálohu vedle něj.
„Obnovit původní“ vrací stav před prvním použitím a odmítne přepsat změny
provedené mezitím mimo aplikaci. Zálohy nemaž, dokud je nepotřebuješ.

Export obsahuje absolutní cestu ke spuštěnému `tbar`; po přesunu aplikace
nebo instalaci balíčku je nutné scénu znovu použít.

## CLI pro lidi a AI nástroje

CLI funguje bez displeje. Výsledky vypisuje jako JSON na standardní výstup;
s `--json` jsou chyby (kromě původního `check`) JSON na chybovém výstupu.
Úspěch vrací kód 0, chyba nenulový. `FILE` obsahuje jednu scénu jako v příkladu
výše, nikoli celý `profiles.json`; `-` čte standardní vstup. Validace ani
import příkazy ve scéně nespouští.

```bash
tbar list --json                  # seznam a aktuálně vybraná scéna
tbar show "Demo" --json           # jediná scéna pro další úpravy
tbar schema --json                # JSON Schema pro import
tbar validate scena.json --json   # kontrola bez zápisu
tbar import scena.json --json     # přidání, bez výběru a použití
tbar import scena.json --replace --json  # nahrazení existující scény se zálohou
tbar select "Demo" --json         # změní výběr, ale ne Touch Bar
tbar export "Demo" --json         # renderer JSON bez použití
tbar apply "Demo" --json          # použije na Touch Baru, nezmění výběr
tbar next --json                  # přepne Touch Bar na další scénu
tbar watch                        # sleduje aktivní okno (běží jako služba)
tbar restore --json               # bezpečné obnovení původního nastavení
tbar doctor --json                # kontroly se stavem a návrhem nápravy, nic nemění
tbar backups list --json          # uchované zálohy scén a rendereru
tbar backups restore ID --json    # vrátí zálohu scén, současné nejdřív zazálohuje
tbar skill install --json         # volitelný návod pro agenty, nepřepisuje existující
tbar help
```

Příkaz `export` bez názvu zachovává původní chování a exportuje vybranou scénu;
`check` nadále poskytuje původní přehled. Přepsání scény vyžaduje `--replace`
a uloží zálohu `profiles.json.backup-*`. `apply` vytváří zálohy rendereru
stejně jako grafické rozhraní. Scény mohou obsahovat **libovolné shellové
příkazy**: před importem a použitím je vždy zkontroluj. Instalace agentního
skill souboru je volitelná a probíhá až na výslovný příkaz do
`~/.agents/skills/tbar/SKILL.md`.

Nová verze editoru při souběžných úpravách detekuje změněný `profiles.json`
a odmítne jej přepsat nebo použít zastaralou scénu. V takovém případě editor
zavři a znovu otevři. Starší verze tuto ochranu nemají: před aktualizací
a souběžným použitím CLI je zavři. Ruční zápisy jiných programů nejsou tímto
zámkem koordinovány, proto při úpravách souboru editor i CLI zavři.

Lokálně sestavený program lze místo `tbar` spustit jako `./build/tbar`;
testy spouští `bash bin/test` po sestavení. Export základní scény byl ověřen
s `omarchy-glance` revize `9c75e5e1d71cf583fe9b02c124cffa272fd7fcb1` na
MacBookPro14,2. Renderer je samostatný projekt pod svou licencí.

## Omezení a další vývoj

Na MacBookPro14,2 T1Bridge uvádí omezení uspávání/probuzení. Přechod vyžaduje
kontrolu kompatibility, zálohu Apple EFI, plán návratu, možnou aktualizaci
jádra a restart. **Nepřepínej konkurenční ovladače za běhu.** Na testovaném
stroji Touch Bar používá T1Bridge DKMS; při původní kontrole byl zvukový modul
mimo správu balíčků. Aktualizace může funkce rozbít. Návod na
[instalaci stacku](../docs/INSTALL.md) není zatím ověřen na čistém systému.

Ovládací tlačítka (hlasitost, jas, podsvícení klávesnice, média) a tlačítko
další scény uživatel potvrdil na panelu MacBookPro14,2 dne 2026-11-21
(`tbar 0.1.0-8`). Automatika podle aplikace na témže stroji přepnula scénu
při přechodu do Firefoxu a zpět a uživatel potvrdil tlačítka scény se
zkratkami přes `wtype`. Chování po restartu ověřeno není; tlačítko mikrofonu
prošlo jen testy. Posuvníky, GIFy, libovolný počet prvků a vlastní grafické ikony
nejsou implementovány.
Budoucí úpravy OpenCore jsou samostatný úkol; tento projekt bootloader nemění.
