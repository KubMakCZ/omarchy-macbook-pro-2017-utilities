# tbar: návrhy a specifikace dalšího vývoje

Sepsáno 2026-12-13 nad `tbar 0.1.0-16`. Dokument navrhuje, **co** udělat a
**jak poznat, že je to hotové**. Není to slib ani popis současného stavu:
co už funguje, je v [tbar/README.md](../tbar/README.md), seznam úkolů a jejich
stav v [ROADMAP.md](../ROADMAP.md). Až se návrh začne realizovat, patří jeho
stav do ROADMAP a tento soubor se jen doplní datovanou poznámkou.

**Poznámka 2026-12-13:** první krok (E6, část E7 a E8) je v `tbar 0.1.0-17`;
co z něj chybí a co je ověřeno, uvádí ROADMAP.

**Poznámka 2026-12-13, E1 a E3:** hotové v `tbar 0.1.0-18` se dvěma odchylkami
od textu níže. Odlišnosti scény se neukládají do vnořeného objektu
`appearance`, ale přímo mezi pole scény, takže formát jedné scény pro
`validate`, `import` a `show` zůstal beze změny. A protože pole scény nejde
„vynechat“ a zároveň tím přebít společnou hodnotu, znamená prázdný text, `0`
nebo `"keyOpacity": 100` ve scéně „tady nic“.

**Poznámka 2026-12-13, E2:** první část je v `tbar 0.1.0-19`. Náhled je oproti
textu níže nahoře přes celou šířku okna a ve dvou řádcích (levá a pravá
polovina lišty), protože lišta je příliš široká na to, aby byla čitelná ve
středním sloupci. Krok zpět, přetahování a výběr v náhledu zbývají.

U každého návrhu je uvedeno, kde se musí pracovat:

- **editor**: stačí změna `tbar`, funguje s původním rendererem omarchy-glance;
- **renderer**: vyžaduje úpravu rendereru. Ta dnes existuje jen jako soukromá
  kopie, protože upstream nemá licenci (viz ROADMAP); veřejně to půjde až po
  vyřešení návrhu [N1](#n1-renderer-s-jasnou-licencí).

## Výchozí stav a co na něm vadí

Zjištěno prohlídkou okna editoru, kódu a konfigurace testovaného stroje:

1. **Okno je jeden dlouhý sloupec.** Nad náhledem je devět řádků nastavení,
   takže náhled a seznam položek jsou při běžné výšce okna pod okrajem.
2. **Pět různých ukládacích tlačítek** (vzhled, tlačítka, spořič s pozadím,
   aplikace, vlastní barva), tři tlačítka „Použít pro všechna rozložení“
   a k tomu „Použít rozložení“. Není zřejmé, co je uložené a co je na panelu.
3. **Vzhled se opakuje v každé scéně.** Barvy, zaoblení, spořič a další volby
   jsou pole scény; jednotný vzhled se udržuje tlačítkem „Použít pro všechna
   rozložení“. Scéna má už přes dvacet polí.
4. **Zálohy se hromadí.** Každá úprava přes CLI s `--replace` a každé „Použít“
   uloží zálohu; na testovaném stroji je 34 záloh scén a 15 záloh rendereru
   bez jakéhokoli úklidu.
5. **Položky se upravují jen v seznamu.** Nejde kliknout do náhledu, přetáhnout
   tlačítko, scénu přejmenovat ani zkopírovat. Chybí krok zpět.
6. **Chybí běžné prvky.** Renderer umí zobrazit výstup libovolného příkazu,
   editor to nenabízí; nejsou hodiny, plochy Hyprlandu ani posuvníky.
7. **Návrat ze scény je ruční.** Tlačítko zpět si musí uživatel přidat sám do
   každé scény, jinak se z ní na panelu nedostane.
8. **Potíže se hlásí pozdě nebo vůbec.** Když je konfigurace rendereru změněná
   mimo editor, přepínání scén tiše selže; oznámení má jen změna tématu.
9. **Editor neví, co renderer umí.** Volby pro upravený renderer se nabízejí
   vždy, jen s šedou poznámkou.
10. **Spotřeba animací není změřená** a animace běží stejně na baterii i na
    síti.

## Přehled návrhů

| Kód | Návrh | Kde | Rozsah |
| --- | --- | --- | --- |
| [E1](#e1-společný-vzhled-oddělený-od-scén) | Společný vzhled oddělený od scén | editor | střední |
| [E2](#e2-nové-uspořádání-okna) | Nové uspořádání okna | editor | velký |
| [E3](#e3-stálý-ovládací-pruh) | Stálý ovládací pruh | editor | malý |
| [E4](#e4-podscény-s-automatickým-návratem) | Podscény s automatickým návratem | editor | střední |
| [E5](#e5-nabídka-scén-na-panelu) | Nabídka scén na panelu | editor | malý |
| [E6](#e6-nové-druhy-položek) | Text z příkazu, hodiny, plochy | editor | malý |
| [E7](#e7-úklid-záloh-a-krok-zpět) | Úklid záloh a krok zpět | editor | malý |
| [E8](#e8-diagnostika-a-oprava-jedním-tlačítkem) | Diagnostika a oprava | editor | malý |
| [E9](#e9-lepší-pravidla-pro-aplikace) | Lepší pravidla pro aplikace | editor | střední |
| [E10](#e10-sdílení-scén-a-angličtina) | Sdílení scén a angličtina | editor | střední |
| [R1](#r1-posuvníky) | Posuvníky hlasitosti a jasu | renderer | velký |
| [R2](#r2-vzhled-jednotlivých-tlačítek) | Barva a ikona s textem u tlačítka | renderer | střední |
| [R3](#r3-dlouhý-stisk) | Dlouhý stisk | renderer | střední |
| [R4](#r4-animace-s-ohledem-na-baterii) | Animace s ohledem na baterii | renderer | malý |
| [R5](#r5-zjištění-schopností-rendereru) | Zjištění schopností rendereru | renderer | malý |
| [N1](#n1-renderer-s-jasnou-licencí) | Renderer s jasnou licencí | rozhodnutí | velký |
| [N2](#n2-automatické-testy-na-githubu) | Automatické testy na GitHubu | projekt | malý |

## Editor

### E1: Společný vzhled oddělený od scén

**Proč.** Vzhled je vlastnost lišty, ne scény. Dnes se drží ve shodě jen
ručně a každá hromadná změna přepíše všechny scény.

**Specifikace.**

- `profiles.json` přejde na `"version": 2` a získá objekt `appearance` se
  všemi dnešními poli vzhledu: `theme`, `escLabel`, `escIcon`, `font`,
  `idleDim`, `screensaver*`, `backgroundImage`, `backgroundStyle`, `key*`.
- Scéna může mít vlastní `appearance` jen s poli, která chce změnit. Výsledný
  vzhled je společný vzhled přepsaný poli scény.
- Soubor verze 1 se při prvním uložení převede: pole shodná ve všech scénách
  se přesunou do společného vzhledu, odlišná zůstanou u scény. Před převodem
  se uloží záloha a starší `tbar` soubor verze 2 odmítne se srozumitelnou
  chybou, ne tichým poškozením.
- CLI: `tbar appearance show --json`, `tbar appearance set FILE --json`.
  `tbar show NAME` vrací scénu bez zděděných polí, `tbar export NAME` výsledek
  po složení.
- Formát jedné scény pro `validate` a `import` zůstane zpětně slučitelný:
  plochá pole vzhledu se přijmou a uloží jako `appearance` scény.

**Hotovo, když:** změna barvy ve společném vzhledu se po „Použít“ projeví ve
všech scénách a vznikne jediná záloha; scéna s vlastní barvou ji zachová;
převod z verze 1 na testovacích datech nezmění výstup `tbar export` žádné
scény (ověřeno testem porovnávajícím export před a po).

### E2: Nové uspořádání okna

**Proč.** Body 1, 2 a 5 výše.

**Specifikace.**

- Tři oblasti: vlevo seznam scén, uprostřed nahoře velký náhled a pod ním
  položky scény, vpravo panel vlastností vybrané věci.
- Seznam scén: přidat, přejmenovat, zkopírovat, smazat, změnit pořadí.
  U scény je značka, je-li právě na panelu a má-li pravidlo pro aplikace.
- Náhled přes celou šířku střední oblasti, s přepínačem vrstvy Fn. Kliknutí
  na prvek v náhledu ho vybere; k tomu editor potřebuje od rendereru
  souřadnice prvků (viz [R5](#r5-zjištění-schopností-rendereru)), do té doby
  se vybírá v seznamu položek.
- Položky se řadí přetažením, včetně přesunu mezi levou, střední a pravou
  částí.
- Panel vlastností má tři záložky: „Položka“, „Scéna“ (název, aplikace,
  odchylky vzhledu) a „Vzhled“ (společný vzhled z E1).
- Změny se ukládají samy. Zůstává jediné tlačítko „Použít na Touch Bar“
  a stavový řádek rozlišuje tři stavy: uloženo a na panelu, uloženo a na
  panelu je starší verze, na panelu je něco jiného.
- Okno použitelné od 900 × 600 bodů bez vodorovného posouvání.

**Hotovo, když:** při okně 900 × 600 je náhled i seznam položek vidět bez
posouvání; všechny dnešní funkce jsou dosažitelné; test rozhraní
(`QT_QPA_PLATFORM=offscreen`) projde vytvoření scény, přidání tlačítka,
změnu pořadí a použití, vše v izolovaném `XDG_CONFIG_HOME`.

### E3: Stálý ovládací pruh

**Proč.** Na Touch Baru v macOS zůstává vpravo jas, hlasitost a další
ovládání bez ohledu na aplikaci. Dnes se taková skupina musí zkopírovat do
každé scény.

**Specifikace.**

- Společný vzhled (E1) získá pole `strip`: seznam nejvýše čtyř položek stejného
  formátu jako položky scény.
- Při exportu se pruh připojí na konec pravé části každé scény. Scéna ho může
  vypnout polem `"strip": false`.
- Limit dvanácti položek scény se pruhu netýká; editor v náhledu upozorní,
  když se části překryjí.

**Hotovo, když:** pruh nastavený jednou je vidět ve všech scénách včetně
scény přepnuté podle aplikace a jde u jedné scény vypnout.

### E4: Podscény s automatickým návratem

**Proč.** Bod 7. Skupina tlačítek „pod“ jiným tlačítkem je základ nástrojů
typu Macro Deck, které uživatel zmiňoval.

**Specifikace.**

- Nový druh položky `back`: vrátí předchozí scénu. Nový příkaz `tbar back`.
- `state.json` ponese zásobník nejvýše osmi scén. Tlačítko `scene` scénu na
  zásobník přidá, `back` ji odebere; ruční „Použít“ zásobník vyprázdní.
- Scéna s polem `"autoBack": true` dostane při exportu tlačítko zpět hned za
  Esc, i když ho v položkách nemá.
- Automatické přepnutí podle aplikace zásobník nemění a po návratu
  z aplikace se obnoví scéna z jeho vrcholu.

**Hotovo, když:** ze scény A tlačítkem do B a z B do C vede `back` zpět do
B a pak do A; test pokrývá i přepnutí aplikace uprostřed.

### E5: Nabídka scén na panelu

**Proč.** „Další scéna“ je při sedmi scénách zdlouhavá.

**Specifikace.** Nový druh položky `scene-menu`. Po stisku se na panelu
zobrazí vygenerovaná scéna: Esc, zpět a tlačítko pro každou scénu (nejvýše
dvanáct, v pořadí seznamu, názvy zkrácené na šířku). Vygenerovaná scéna se
neukládá mezi scény; vzniká při exportu. Vyžaduje E4.

**Hotovo, když:** z nabídky jde přejít na kteroukoli scénu jedním dotykem
a `back` vrátí scénu, ze které byla nabídka otevřena.

### E6: Nové druhy položek

**Specifikace.**

| `kind` | Zobrazí | Pole |
| --- | --- | --- |
| `text` | první řádek výstupu příkazu | `command`, `interval` 1–3600 s, volitelně `tap` (příkaz po dotyku) |
| `clock` | čas | `format` (strftime, výchozí `%H:%M`) |
| `workspaces` | plochy Hyprlandu, aktivní zvýrazněná | bez polí; dotyk přepne plochu |

`text` využívá prvek rendereru `command`, který editor dosud neuměl nabídnout.
`clock` a `workspaces` jsou `text` s připraveným příkazem, takže nepotřebují
renderer. Příkaz položky `text` se spouští opakovaně **i při zamčené
obrazovce** a jeho výstup je na panelu vidět; editor na to při přidání
upozorní a dotykový příkaz `tap` prochází stejnou kontrolou zámku jako
tlačítka.

**Hotovo, když:** scéna s hodinami a plochami projde validací, schéma, návod
pro agenty a tabulka v README jsou doplněné a test ověří vygenerovaný příkaz.

### E7: Úklid záloh a krok zpět

**Specifikace.**

- Editor drží nejvýše dvacet záloh `profiles.json` a dvacet záloh rendereru;
  starší maže při vytvoření nové. Záloha původního stavu
  (`original-renderer.json`) se nemaže nikdy.
- `tbar backups list --json` a `tbar backups restore ID --json`.
- V okně „Zpět“ a „Znovu“ (Ctrl+Z, Ctrl+Shift+Z) nad změnami scén v běžícím
  editoru; krok zpět nikdy sám nezapisuje na Touch Bar.

**Hotovo, když:** po třiceti úpravách existuje dvacet záloh a test ověří, že
obnovení vrátí přesný obsah souboru.

### E8: Diagnostika a oprava jedním tlačítkem

**Proč.** Bod 8.

**Specifikace.**

- `tbar doctor --json` vypíše seznam kontrol se stavem `ok`, `warn` nebo
  `fail`: renderer nalezen a jeho verze, služby `t1-touchbar` a
  `omarchy-glance`, shoda konfigurace rendereru s tím, co editor zapsal,
  platnost scén, hook pro změnu tématu, služba `tbar-watch`, dostupnost
  `notify-send` a `wtype`, existence obrázků uvedených ve scénách.
- U kontroly, kterou umí editor napravit bez rizika, je pole `fix` s příkazem
  (typicky znovu použít scénu). `tbar doctor` sám nic nemění.
- Okno ukáže nahoře pruh jen tehdy, když některá kontrola není `ok`,
  s tlačítkem na nápravu a potvrzením před zápisem.
- Neúspěšné přepnutí scény tlačítkem nebo podle aplikace pošle oznámení
  stejně jako neúspěšná změna tématu, nejvýše jednou za minutu.

**Hotovo, když:** ručně změněná konfigurace rendereru se v `doctor` ukáže
jako `warn` s nápravou a v okně jako pruh; testy pokrývají každý stav.

### E9: Lepší pravidla pro aplikace

**Specifikace.** Pole `apps` zůstane a přibude `rules`: seznam objektů
s `class` a volitelně `title` (regulární výraz, nejvýše 200 znaků, bez
zpětných odkazů) a `workspace`. Vyhrává první shoda v pořadí scén.
V okně „Zachytit aktivní okno“: po odpočtu tří sekund editor přečte třídu
a titulek aktivního okna a nabídne je jako pravidlo. Dočasné vypnutí
automatiky příkazem `tbar watch pause` do příští ruční změny scény.

**Hotovo, když:** dvě scény pro stejnou aplikaci se rozliší podle titulku
a test s napodobeným Hyprlandem to ověří.

### E10: Sdílení scén a angličtina

**Specifikace.** V okně „Importovat“ a „Exportovat“ scénu do souboru; import
ukáže všechny příkazy scény a vyžádá potvrzení. Složka `tbar/examples/`
s hotovými scénami (bez osobních údajů) a snímky. Anglický překlad
`tbar/README.md` a hlavních návodů; texty okna už anglicky jsou.

**Hotovo, když:** scéna vyvezená na jednom účtu se doveze na jiném a import
bez potvrzení příkazů nic neuloží.

## Renderer

Tyto návrhy potřebují úpravu rendereru. Technicky jsou proveditelné v soukromé
kopii (stejnou cestou vznikl spořič a zaoblená tlačítka), veřejně až po N1.

### R1: Posuvníky

**Proč.** Na Touch Baru v macOS se jas a hlasitost mění tažením. Uživatel
o to žádal; dnes jsou to tlačítka − a +.

**Specifikace.** Nový prvek `slider` s poli `get` (příkaz vracející 0–100),
`set` (příkaz se zástupným znakem `{}` pro hodnotu), `icon` a `width`
(200–600 bodů). Renderer už sleduje vodorovnou polohu dotyku; při tažení
překreslí jezdec okamžitě a `set` volá nejvýše desetkrát za sekundu, poslední
hodnotu vždy. Hodnotu čte příkazem `get` při zobrazení a pak každé dvě
sekundy, aby odpovídala změnám z klávesnice. V editoru druh položky
`control` získá varianty `volume-slider`, `brightness-slider`
a `keyboard-slider`.

**Hotovo, když:** tažení po posuvníku plynule mění hlasitost bez viditelného
zpoždění jezdce, změna hlasitosti klávesou se na posuvníku projeví do dvou
sekund a zátěž při tažení je změřená a zapsaná.

### R2: Vzhled jednotlivých tlačítek

**Specifikace.** Pole položky `color` (`#rrggbb` nebo název barvy tématu)
pro plochu tlačítka a možnost zobrazit ikonu i text zároveň (`icon` a `label`
vedle sebe). Barva textu se volí podle jasu plochy stejně jako u vlastní
barvy scény. Volitelně přechod plochy `keyGradient` 0–30 % (nahoře světlejší).

**Hotovo, když:** scéna se třemi různě barevnými tlačítky odpovídá náhledu
a barvy z tématu se po změně skinu přepíšou.

### R3: Dlouhý stisk

**Specifikace.** Pole položky `hold`: příkaz spuštěný po podržení 0,5 s;
krátký dotyk dál spouští `command`. U tlačítek s opakováním (hlasitost, jas)
se `hold` nenabízí. Tlačítko s `hold` má v rohu drobnou značku.

**Hotovo, když:** krátký a dlouhý stisk spouštějí různé příkazy a test
rendereru pokrývá hranici 0,5 s.

### R4: Animace s ohledem na baterii

**Proč.** Bod 10.

**Specifikace.**

- Nejdřív změřit: příkon z `/sys/class/power_supply/BAT*/power_now` po deseti
  minutách ve čtyřech stavech (bez animace, animace pod tlačítky, spořič,
  ztlumená lišta) při stejném jasu displeje. Výsledky s datem do
  [HARDWARE.md](HARDWARE.md).
- Volba `animateOnBattery` (výchozí vypnuto): při napájení z baterie se
  animace pod tlačítky zastaví a spořič použije ztlumení místo animace.
- Volba `animationFps` 4–30 oddělená od spořiče.

**Hotovo, když:** měření je zapsané a po odpojení napájení se animace do pěti
sekund zastaví.

### R5: Zjištění schopností rendereru

**Specifikace.** Renderer odpoví na `omarchy-glance features` řádkem JSON se
seznamem schopností (`screensaver`, `keyRadius`, `slider`, …) a příkaz
`omarchy-glance layout out.json` zapíše obdélníky prvků naposledy
vykresleného náhledu. Editor podle seznamu skryje volby, které renderer
neumí; u původního rendereru, který příkaz nezná, předpokládá prázdný seznam.
Obdélníky použije E2 pro výběr kliknutím do náhledu.

**Hotovo, když:** s původním rendererem editor nenabízí spořič ani zaoblení
a s upraveným ano, bez ručního nastavení.

## Rozhodnutí a projekt

### N1: Renderer s jasnou licencí

Všechny návrhy R a už hotový spořič, animace a stylizace tlačítek zůstanou
jen na jednom stroji, dokud nebude existovat renderer, který smí projekt
šířit. Možnosti, od nejlevnější:

1. **Autor přidá licenci.** Zpráva s prosbou je připravená (2026-11-21);
   jestli byla odeslána a s jakým výsledkem, není v projektu zaznamenáno.
   Při svobodné licenci stačí nabídnout změny jako příspěvek nebo vést fork.
2. **Vlastní renderer.** Nový program pod MIT nad protokolem T1Bridge, psaný
   bez přebírání cizího kódu. Rozsah: připojení k T1Bridge a předávání snímků,
   rozložení tří částí, tlačítka, text, grafy, dotyk a Esc, vrstva Fn. Hrubý
   odhad je několik tisíc řádků; přesněji půjde říct až po prototypu, který
   vykreslí jedno tlačítko a přijme dotyk.
3. **Zůstat u soukromé kopie.** Nic nestojí, ale projekt pak ostatním nabídne
   jen to, co umí původní renderer.

**Doporučení:** počkat na odpověď do konce ledna 2027; bez ní udělat prototyp
z bodu 2 a podle něj rozhodnout. Rozhodnutí je na vlastníkovi projektu.

### N2: Automatické testy na GitHubu

GitHub Actions v kontejneru Arch Linuxu: kontrola skriptů (`bash -n`,
`shellcheck`), `python3 tests/installer_test.py`, sestavení a testy `tbar`,
kontrola, že `tbar schema` je platné JSON Schema a že příklady v README jím
projdou. Je to už úkol v ROADMAP; s rostoucím editorem je důležitější.

## Navržené pořadí

1. **Rychlé přínosy v editoru:** E6, E7, E8. Malý rozsah, okamžitý užitek,
   nezávisí na ničem dalším.
2. **Základ formátu:** E1 a s ním E3. Musí být před přestavbou okna, aby se
   okno nestavělo nad formátem, který se vzápětí změní.
3. **Okno:** E2, potom E4 a E5.
4. **Měření a baterie:** R4. Jde udělat kdykoli a výsledek ovlivní, jak moc
   doporučovat animace.
5. **Renderer:** R5, R1, R2, R3, v soukromé kopii průběžně; veřejně až po N1.
6. **Veřejnost:** N2, E10, E9.

Každý krok znamená změnu formátu nebo chování, takže platí pravidla z
[AGENTS.md](../AGENTS.md): validace, schéma, návod pro agenty, příklad, tabulka
v README a testy se mění společně, zvyšuje se `pkgrel` a nic se neoznačuje za
funkční bez ověření na skutečném panelu.
