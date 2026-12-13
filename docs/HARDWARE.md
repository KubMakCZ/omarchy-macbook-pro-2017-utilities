# Hardware: stav, známé potíže a workaroundy

Platí pro jeden **MacBookPro14,2 (13" 2017, Touch Bar, T1)**. Naposledy
zkontrolováno 2026-12-13 s Omarchy 4.6.1, jádrem `7.3.6-17-omarchy`,
`t1bridge` a `t1bridge-dkms` 0.1.12-1 a `t1bridge-omarchy` 0.2.2-1. Starší
pozorování nejsou důkazem současného stavu; vlastní stroj si ověř pomocí
`bash setup.sh --check`. Podrobnosti se mění s verzí jádra, proto před zásahem
zkontroluj i aktuální
[ArchWiki](https://wiki.archlinux.org/title/MacBookPro14,2).

## Přehled

| Součást | Ovladač nebo balíček | Stav | Neověřeno |
| --- | --- | --- | --- |
| Klávesnice, touchpad | `applespi` (v jádře) | funguje | |
| Wi-Fi BCM43602 | `brcmfmac`, `linux-firmware-broadcom` | připojení funguje | 5 GHz, stav po uspání |
| Reproduktory, mikrofon | `snd_hda_codec_cs8409` (mimo balíčky) | potvrzeno uživatelem | sluchátka |
| Touch Bar | `t1bridge`, `t1bridge-dkms`, `omarchy-glance` | zobrazení, Esc, dotyk, popupy i po restartu | uspání |
| USB porty | workaround `omarchy-mbp-usb-power.service` | funguje po restartu | spotřeba, stav po uspání |
| iBridge `05ac:8600`, kamera | detekováno | | skutečná funkce kamery |
| Bluetooth, externí monitor, USB-C zařízení | | | vše |
| Touch ID | experimentální podpora v T1Bridge | nenastaveno | vše |
| Uspání a probuzení | | **nefunguje**, počítač se neprobudí; hibernace se neobnoví | `s2idle` |
| Klávesa `n` | `applespi` | zdvojuje se: naměřeny odskoky spínače i pomalé uvolnění | účinek delší prodlevy |

## Wi-Fi

BCM43602 používá `brcmfmac` a balíček `linux-firmware-broadcom`. Funkční
ovladač není důvod preventivně instalovat `broadcom-wl` jen proto, že čip má
značku Broadcom. Stav ukáže `omarchy network status`.

## Klávesnice a touchpad

Obojí obsluhuje vestavěný `applespi`. V DKMS zůstaly staré položky
`applespi` a `macbook12-spi-driver` ve stavu `added`: pro současné jádro nejsou
sestavené a nepoužívají se. Rozložení a zkratky popisuje [TIPY.md](../TIPY.md).

## Zvuk

Reproduktory i mikrofon podle uživatele fungují (potvrzeno s jádrem 7.2.15).
Tehdy byl modul `snd_hda_codec_cs8409` nainstalován ručně mimo správu balíčků
(`/lib/modules/<jádro>/updates/codecs/`). S jádrem `7.3.6-17-omarchy`
(kontrola 2026-12-13) se načítá přímo z jádra
(`kernel/sound/hda/codecs/cirrus/`), ruční kopie už neexistuje a systém vidí
výstup „Built-in Audio“; **skutečný zvuk po této aktualizaci uživatel ještě
nepotvrdil**.

## Touch Bar

Na testovaném stroji běží **T1Bridge a omarchy-glance**. Při potížích:

```bash
systemctl --user status t1-touchbar.service omarchy-glance.service --no-pager
```

```bash
sudo t1bridge status
```

Instalaci a návrat na vestavěný renderer popisuje [INSTALL.md](INSTALL.md),
vlastní scény [tbar/README.md](../tbar/README.md). `keybag: not-enrolled`
ve výpisu není potvrzení funkčního Touch ID.

Alternativní [apple-touchbar-driver](https://github.com/Phennova/apple-touchbar-driver)
se pro tehdejší jádro sestavil, ale **nebyl nainstalován ani vyzkoušen**. Jeho
instalační skript mění DKMS a systémové služby; nejprve ověř kompatibilitu
s existujícím nastavením.

### Starý firmwareový ovladač (historie)

Před přechodem na T1Bridge převzal jedno rozhraní iBridge `hid-sensor-hub`.
Repozitář proto obsahuje starší službu, která rozhraní znovu připojí k již
nainstalovanému ovladači `apple-ibridge-hid`:

```bash
sudo bash install-touchbar-service.sh
```

**Nepoužívat společně s T1Bridge, `tiny-dfr` ani jiným rendererem.**
Instalátor odmítne běžet, když najde nainstalovaný nebo aktivní T1Bridge.
Služba sama ovladač neinstaluje a po aktualizaci jádra nemusí fungovat. Restart
byl v tehdejším režimu ověřen, uspání nikoli. Vlastní tlačítka z `tbar` tento
režim nepodporuje.

## USB zařízení se po odpojení znovu neobjeví

Po odpojení flešek se nová USB zařízení přestala hlásit jádru, přestože
`udiskie` běžel a staré přípojné body zmizely. Pomohlo vypnutí runtime
uspávání obou externích USB řadičů. Jde o **předběžně ověřený workaround,
nikoli potvrzenou příčinu**.

Trvalé nastavení při každém startu (jen MacBookPro14,2 s odpovídajícími PCI
řadiči `8086:15d4` na adresách `06:00.0` a `7c:00.0`):

```bash
sudo bash install-usb-power-service.sh
```

```bash
systemctl status omarchy-mbp-usb-power.service --no-pager
```

Služba nastaví `power/control=on` u obou řadičů. Může mírně zvýšit spotřebu;
po restartu byla ověřena, po uspání nikoli. Pokud nové zařízení nevidí ani
`lsblk`, přeinstalace `udiskie` to nevyřeší.

Návrat k automatickému uspávání řadičů:

```bash
sudo systemctl disable --now omarchy-mbp-usb-power.service
```

```bash
sudo sh -c 'echo auto > /sys/bus/pci/devices/0000:06:00.0/power/control; echo auto > /sys/bus/pci/devices/0000:7c:00.0/power/control'
```

Disky před odpojením vždy vysuň. Při hlášení nečistého FAT/exFAT zkontroluj
souborový systém až po odpojení oddílu a před opravou zazálohuj důležitá data.

## Uspání a probuzení

**Uspání do RAM na testovaném stroji nefunguje.** Upstream T1Bridge uvádí
systémové suspend/resume pro T1 jako nepodporované. Systémový log z 2026-11-11
to potvrzuje: po zavření víka následuje `PM: suspend entry (deep)` a žádný
záznam o probuzení; počítač bylo nutné vypnout podržením tlačítka napájení.
Uživatel tentýž stav hlásil znovu 2026-11-20.

Ve výchozím nastavení Omarchy zavření víka počítač uspí. Vynucenému vypnutí
(a možné ztrátě dat) předejde vypnutí uspání do RAM:

```bash
bash setup.sh --no-suspend
```

Příkaz přidá `/etc/systemd/logind.conf.d/60-omarchy-mbp-no-suspend.conf`
(zavření víka a klávesa uspání se ignorují),
`/etc/systemd/sleep.conf.d/60-omarchy-mbp-no-suspend.conf` (systém uspání do
RAM vůbec nenabízí) a zamaskuje `suspend.target`,
`suspend-then-hibernate.target` a `hybrid-sleep.target`, takže počítač neuspí
ani nabídka nebo nečinnost. Hibernace a vypnutí zůstávají. Existující odlišnou
konfiguraci nepřepíše.

Druhý soubor řeší vybitou baterii: 2026-11-20 počítač nezamrzl kvůli víku, ale
protože UPower při téměř vybité baterii sám vyžádal `suspend-then-hibernate`
(log: `PM: suspend entry (deep)` bez probuzení). Třetí soubor,
`/etc/UPower/UPower.conf.d/60-omarchy-mbp-no-suspend.conf`, proto UPower
nastaví `CriticalPowerAction=PowerOff`: při téměř vybité baterii se počítač
čistě vypne. Bez něj UPower 1.91.5 dál hlásil kritickou akci `Sleep`; po
instalaci 2026-11-21 hlásí `PowerOff`. Skutečné vybití 2026-11-21 ve 21:46 to
potvrdilo: `upowerd` požádal o vypnutí, systém se čistě vypnul a následující
start proběhl bez chyb souborového systému.
Návrat:

```bash
bash setup.sh --suspend-restore
```

Důsledky: zavřený notebook dál běží a vybíjí baterii.

Omarchy 4.5.0 při zavření víka na tomto stroji **nezamkne ani nezhasne
displej**: Touch Bar se přes `appletbdrm` hlásí jako připojený displej
`card0-USB-1`, `omarchy-hw-external-monitors` ho proto má za externí monitor
a Omarchy předpokládá režim v doku. Zamknutí a zhasnutí displeje i podsvícení
klávesnice přidá vazba v `~/.config/hypr/bindings.lua`, která externí monitory
počítá podle Hyprlandu (ten Touch Bar jako monitor nevede):

```lua
o.bind("switch:on:Lid Switch", nil,
  [==[logger -t mbp-lid "closed"; [ "$(hyprctl monitors all -j | jq '[.[] | select(.name | test("^(eDP|LVDS|DSI)-") | not)] | length')" = 0 ] && { omarchy-brightness-display off; omarchy-brightness-keyboard --no-osd off; omarchy-system-lock; sleep 1; omarchy-hw-laptop-closed && omarchy-brightness-display off; logger -t mbp-lid "display off done"; }]==],
  { locked = true })
o.bind("switch:off:Lid Switch", nil,
  [[logger -t mbp-lid "opened"; omarchy-brightness-display on; omarchy-brightness-keyboard --no-osd restore]],
  { locked = true })
```

Stav 2026-11-21 (Hyprland 0.56.2, Omarchy 4.5.0): při zavření víka na 26 s se
vazba podle logu (`journalctl -t mbp-lid`) spustila a displej zhasla, po
otevření ho rozsvítila a **uživatel potvrdil zamykací obrazovku**. Že displej
pod víkem opravdu nesvítil, uživatel pohledem nepotvrdil. Touch Bar zůstává
svítit. Víko zavřené jen asi na vteřinu nestačí poznat rozdíl.

**Hibernace se neobnovila** (zkouška 2026-11-21, jádro `7.2.15-1-omarchy`,
systemd 262): `systemctl hibernate` obraz uložil a počítač se vypnul
(`PM: hibernation: hibernation entry`), ale první zapnutí se zaseklo a až
vynucený restart naběhl jako čistý start bez obnovení relace. Příčina není
určena; jde o jediný pokus. Na zavření víka proto hibernace nastavena není.
Ochrana výše proto při téměř vybité baterii počítač vypíná, nehibernuje.

Neověřená možnost k budoucímu vyzkoušení je mělčí režim `s2idle`. Zkoušej ho
jen s uloženou prací a zálohou.

## Zdvojená písmena na klávesnici

Na testovaném stroji se při psaní zdvojuje hlavně `n`. Ovladač `applespi`
v logu žádné chyby nehlásí. Možné příčiny jsou dvě a liší se řešením:

- **Odskok spínače**: známá vada klávesnic MacBooků 2016–2019; klávesa při
  jednom stisku sepne dvakrát. Pomůže vyčištění nebo softwarový filtr.
- **Pomalé uvolnění klávesy** v kombinaci s krátkou prodlevou opakování
  (zde 250 ms): pomůže delší prodleva.

Rozliší to měření, které vypíše jen souhrn podezřelých kláves a napsaný text
neukládá:

```bash
bash setup.sh --keyboard-check
```

Prodlevu opakování lze dočasně (do příštího načtení konfigurace) prodloužit
a vyzkoušet bez instalace čehokoli:

```bash
hyprctl keyword input:repeat_delay 600
```

Měření 2026-11-21 (159 stisků za minutu) ukázalo **obě příčiny**:

- odskoky: `N` 2× z 24 stisků (nejkratší 13 ms), `C` 1× ze 7 (24 ms), `H` 1×
  z 5 (34 ms). Nový stisk 13 ms po uvolnění člověk neudělá, jde o vadu spínače;
- dlouhé stisky 349–407 ms u `G`, `H` a `B`, tedy nad výchozí prodlevou 250 ms.

Proti dlouhým stiskům je od téhož dne v `~/.config/hypr/input.lua` trvale
`hl.config({ input = { repeat_delay = 450 } })`; zda to při běžném psaní
pomáhá, uživatel zatím nepotvrdil. Odskoky delší prodleva neřeší a softwarový
filtr odskoků v projektu není. Vzorek je malý, měření stojí za zopakování.

## Po aktualizaci jádra

Aktualizace z jádra 7.2.15 na `7.3.6-17-omarchy` a z Omarchy 4.5.0 na 4.6.1
(zkontrolováno 2026-12-13): `t1bridge-dkms` 0.1.12 se pro nové jádro sestavil,
moduly `t1_cfgsel`, `appletbdrm` a `apple_t1_ncm` jsou načtené, služby Touch
Baru běží, Wi-Fi je připojená a ochrana uspání i vazba víka zůstaly platné.
Funkce na panelu a zvuk po aktualizaci uživatel zatím zvlášť nepotvrdil.

Kompatibilita s budoucími jádry není zaručená. Aktualizuj přes
`omarchy update` a **před restartem** ověř:

1. `dkms status` ukazuje `t1bridge-dkms` jako `installed` pro nové jádro.
2. Instalace proběhla bez chyb včetně tvorby initramfs/UKI.
3. Máš po ruce obnovovací USB; ve výběru Limine jde zvolit starší snapshot.

Po restartu zkontroluj Touch Bar, zvuk, Wi-Fi a USB pomocí
`bash setup.sh --check` a skutečným vyzkoušením.

## Diagnostika a sdílení výstupu

```bash
bash diagnose.sh
```

Výstup ukazuje model, jádro, verze balíčků, stav ovladačů, DKMS, služeb
a síťových rozhraní. Záměrně neobsahuje názvy Wi-Fi sítí ani MAC adresy,
přesto jej před zveřejněním vždy zkontroluj.
