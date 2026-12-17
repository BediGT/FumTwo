# Parametry materiałów i profili amunicji

Wartości do wpisania w zasoby danych `URealMaterialDataAsset` i `UProjectileProfileDataAsset`.
Jednostki zgodne z kodem: Pa, kg/m³, m (kaliber i długość efektywna w metrach), `Cd` bezwymiarowy.

## Materiały (`URealMaterialDataAsset`)

Granica plastyczności Y: tam, gdzie to możliwe, dynamiczna wartość podana przez Rosenberga i Dekela
(ta sama, której użyto przy dopasowaniu wzorów na opór celu R_t). Dla mosiądzu i ołowiu brak wartości
dynamicznych, więc podano wartości statyczne (zwykle niższe od dynamicznych, więc opór tych materiałów
będzie raczej zaniżony).

| Asset | Materiał | YieldStrength [Pa] | YoungModulus [Pa] | Density [kg/m³] | Źródła |
|---|---|---|---|---|---|
| Aluminium | stop 6061-T651 | 0.42e9 | 69e9 | 2700 | [R] s. 58 (Y, E); [ASM-6061] (ρ) |
| SoftSteel | stal o niskiej wytrzymałości (bez konkretnego gatunku) | 0.5e9 | 200e9 | 7850 | [R] s. 61 (Y, E), s. 171 (ρ) |
| HardSteel | stal VAR 4340 | 1.14e9 | 200e9 | 7850 | [R] s. 107 (Y), s. 61 (E), s. 171 (ρ); [Piekutowski1999] s. 724 (Y = 1140 MPa dla Rc 38) |
| Titanium | stop Ti-6Al-4V | 1.2e9 | 113.8e9 | 4430 | [R] s. 42 (Y); [ASM-Ti64] (E, ρ) |
| Tungsten | stop ciężki 90W-7Ni-3Fe (WHA) | 1.2e9 | 340e9 | 17300 | [R] s. 193 (Y), s. 171 (ρ); [Plansee-D170] (E) |
| Copper | miedź beztlenowa C10100 | 0.2e9 | 117e9 | 8940 | [R] s. 193 (Y); [CDA-C10100] (E = 17 000 ksi, ρ) |
| Brass | mosiądz C26000 (CuZn30), stan H02 | 0.24e9 | 110e9 | 8530 | [ASTM-B927] przez [Concast] (Y, wartość statyczna); [CDA-C26000] (E, ρ) |
| Lead | ołów | 0.011e9 | 14e9 | 11340 | [Callister] (Y, E, wartości statyczne); [Goodfellow] (ρ) |

Uwagi:
- SoftSteel: 0,5 GPa to najniższa wytrzymałość stali analizowana przez Rosenberga (symulacje, s. 61).
  Dla konkretnego gatunku (np. S355) trzeba znaleźć jego dynamiczną granicę plastyczności.
- Tungsten: Rosenberg podaje dla prętów WHA Y = 1,0 GPa (s. 171), 1,2 GPa (s. 193) i 1,5 GPa (s. 231);
  przyjęto wartość środkową.
- Wzory na R_t dopasowano dla aluminium i stali o Y = 0,05–0,8 GPa; dla ołowiu, wolframu i tytanu
  są stosowane poza tym zakresem (opisane w pracy w 3.4).

### Sprawdzenie źródeł materiałów (16.12.2026)

Rosenberg i Dekel [R]: każdą cytowaną stronę sprawdzono w pliku .txt (numer strony drukowanej, nie strony PDF).

| Asset | Wartość | Źródło | Wynik |
|---|---|---|---|
| Aluminium | Y = 0,42 GPa, E = 69 GPa | [R] s. 58 | zgodne (6061-T651, krzywa z pręta Kolsky'ego, użyte w równaniu 3.9) |
| Aluminium | ρ = 2,7 g/cm³ | [ASM-6061] | zgodne (ASM podaje też E = 68,9 GPa) |
| SoftSteel | Y = 0,5 GPa, E = 200 GPa | [R] s. 61 | zgodne (cele stalowe o Y = 0,5; 1,0; 1,5 GPa w symulacjach) |
| SoftSteel, HardSteel | ρ = 7,85 g/cm³ | [R] s. 171 | zgodne (gęstość celów stalowych w przykładzie modelu AT) |
| HardSteel | Y = 1,14 GPa | [R] s. 107; [Piekutowski1999] s. 724 | zgodne w obu |
| Titanium | Y = 1,2 GPa | [R] s. 42 | zgodne (Ti-6Al-4V) |
| Titanium | E = 113,8 GPa, ρ = 4,43 g/cm³ | [ASM-Ti64] | zgodne |
| Tungsten | Y = 1,0 / 1,2 / 1,5 GPa | [R] s. 171 / 193 / 231 | zgodne |
| Tungsten | ρ = 17,3 g/cm³ | [R] s. 171 | zgodne, ale zob. uwaga niżej |
| Tungsten | E = 340 GPa | [Plansee-D170] | zgodne (Matmatch: D170, 90 % W, E = 340 GPa, ρ = 17 g/cm³) |
| Copper | Y = 0,2 GPa | [R] s. 193 | zgodne (s. 193 podaje σ_y = 1,2 GPa dla WHA i 0,2 GPa dla miedzi) |
| Copper | E = 17 000 ksi = 117 GPa, ρ = 0,323 lb/in³ = 8,94 g/cm³ | [CDA-C10100] | zgodne (te same liczby w kartach dostawców C10100) |
| Brass | Y = 241 MPa | [Concast] (ASTM B927/B927M-23) | zgodne, ale to **minimum** dla H02 i prętów poniżej 1/2 cala; dla 1/2–1 cala 220 MPa, powyżej 1 cala 205 MPa |
| Brass | E = 16 000 ksi = 110 GPa, ρ = 0,308 lb/in³ = 8,53 g/cm³ | [Concast] („physical properties provided by CDA”) | zgodne |
| Lead | Y = 11 MPa, E = 14 GPa | [Callister] | zgodne z wtórnym cytatem: strona Princeton MAE 324 podaje te wartości za Callisterem (wyd. z 1994 r.); samej książki nie sprawdzono |
| Lead | ρ = 11 340 kg/m³ | [Goodfellow] | nie sprawdzono (Princeton/Callister: 11,4 Mg/m³) |

Do poprawy albo dopisania w pracy:
- **Tungsten, niespójna gęstość i opis:** 17,3 g/cm³ to gęstość prętów WHA u Rosenberga (s. 171), a opis
  „90W-7Ni-3Fe” i moduł E pochodzą z Densimetu D170, który ma 17,0 g/cm³. Albo zmienić ρ na 17 000
  (wszystko z D170), albo opisać materiał jako „stop ciężki wolframu (WHA) jak u Rosenberga” i zaznaczyć,
  że E przyjęto z D170 jako typową wartość. Różnica 1,8 % w gęstości nie ma praktycznego wpływu na symulację.
- **Brass:** w pracy pisać „minimalna granica plastyczności wg ASTM B927 dla stanu H02”, a nie po prostu
  „granica plastyczności”.
- **Lead:** do bibliografii potrzebne wydanie i strona Callistera (tabela własności metali w dodatku), albo
  cytować inne źródło pierwotne. Obecnie wartości są potwierdzone tylko wtórnie.
- **Titanium, Copper:** na s. 42 i 193 Rosenberg podaje te wartości przy okazji innego tematu (s. 42: porównanie
  wytrzymałości materiałów, s. 193: skalowanie dla prętów miedzianych i WHA). Wartości są poprawne, ale w pracy
  lepiej napisać „wartość przyjęta za [R]”, a nie sugerować, że to dane do tego modelu.

## Profile amunicji (`UProjectileProfileDataAsset`)

Profile to przykładowe ustawienia dla projektanta, a nie dane, które model musi odtwarzać. Projektant może
utworzyć pocisk o dowolnych parametrach (np. kaliber 1 mm) i system ma go obsłużyć. Wartości poniżej tylko
przybliżają popularne naboje; źródła podano pomocniczo i nie wymagają naukowego pokrycia.
Źródeł wymagają natomiast parametry materiałów (tabela wyżej), bo od nich zależy opór celu i wynik modelu.

Długość efektywna z równania L_eff = m / (π r² ρ_p), dla gęstości materiału pocisku z tabeli materiałów.
Pociski płaszczowe opisano jednym materiałem: tym, który stanowi większość masy (dla AP: stalowy rdzeń).

| Profil | Masa | Caliber [m] | Materiał pocisku | EffectiveLength [m] | AerodynamicCoefficient | Źródła |
|---|---|---|---|---|---|---|
| .338 Lapua Magnum, Scenar 250 gr (GB488) | 16,2 g | 0.00860 | Lead | 0.0246 | 0.26 | [Lapua-GB488] |
| 5,56×45 M855 | 4,04 g | 0.00569 | Lead (albo HardSteel: L_eff = 0.0202) | 0.0140 | 0.31 | [ARL-M855] |
| 7,62×51 M80 | 9,53 g (147 gr) | 0.00782 | Lead | 0.0175 | 0.32 | [Carlucci] s. 257 |
| .50 BMG M8 API (karabin M107) | 40,3 g (622,5 gr) | 0.0127 | HardSteel | 0.0406 | 0.29 | [TM43] s. 9-19 (masa); kaliber nominalny 12,7 mm (zob. niżej); [TM-M107] WP 0019 00 (amunicja dopuszczona do M107); [Carlucci] s. 260 (Cd M33) |
| 9 mm Luger FMJ 124 gr | 8,04 g | 0.00902 | Lead | 0.0111 | 0.37 | [Federal-AE9] |

### Skąd wartości Cd

Symulacja używa stałego Cd, dlatego Cd dopasowano tak, żeby przy stałym Cd odtworzyć spadek prędkości
z tabel. Bez grawitacji i przy stałym Cd: v(x) = v0 · exp(−k x), k = ρ Cd A / (2 m), więc

    Cd = 2 m ln(v0 / v1) / (ρ A Δx)

| Profil | Dane wejściowe | ρ powietrza | Wynik |
|---|---|---|---|
| .338 LM Scenar | 890 → 748 m/s na 300 m (tabela Lapua) | 1,225 kg/m³ (założona) | 0,264 (0–600 m: 0,277) |
| M80 | 2810 → 1960 ft/s na 400 yd (Carlucci, zad. 20) | 0,0751 lbm/ft³ = 1,203 kg/m³ (podana) | 0,324 (500 yd: 0,335; 600 yd: 0,346) |
| 9 mm FMJ | 1150 → 977 ft/s na 100 yd (tabela Federal) | 1,225 kg/m³ (założona) | 0,366 |
| M855 | pomiar C_X0 = 0,29–0,33 dla Mach 2,46–2,62 (ARL, tab. 8) | — | 0,31 |
| .50 M8 API | C_D = 0,2938 dla M33 Ball przy 3013 ft/s (Carlucci, zad. 25) | — | 0,29 |

.50 M8 API: Cd przyjęto z M33 Ball. M33 zaprojektowano jako balistyczny odpowiednik M8 API [DTIC-M33],
a w [TM43] oba naboje mają tę samą prędkość: 2910 ft/s (887 m/s) 78 ft od wylotu lufy (s. 9-19 i 9-29).
Trzeba to zaznaczyć w pracy.

## Wyniki sprawdzenia źródeł (16.12.2026)

### Profil .50 BMG: zmieniony z M2 AP na M8 API dla karabinu M107 (Barrett)

Powód zmiany: masy pocisku M2 AP nie ma w źródle pierwotnym (szczegóły niżej), a profil ma odpowiadać
amunicji karabinu wyborowego M107 (wojskowa wersja Barretta M82A1).

Dane M8 API i ich źródła:

| Wielkość | Wartość | Źródło |
|---|---|---|
| masa pocisku | 622,5 gr = 40,34 g | [TM43] s. 9-19 |
| masa naboju | 1764 gr | [TM43] s. 9-19 |
| prędkość | 2910 ft/s (887 m/s) 78 ft od wylotu lufy | [TM43] s. 9-19 |
| ładunek zapalający | IM 11, 15 gr | [TM43] s. 9-19 |
| średnica w modelu | 12,7 mm (kaliber nominalny) | decyzja; dla porównania [CIP-50]: pocisk 12,98 mm, lufa: pola 12,66 mm, bruzdy 12,93 mm |
| dopuszczenie do M107 | M8 na liście amunicji dopuszczonej (obok Mk 211 Mod 0, M33, M17, M20, M1A1) | [TM-M107] WP 0019 00, tab. 1, s. 0019 00-3; także WP 0002 00, tab. 1, s. 0002 00-7 |
| Cd | 0,29 (z M33 Ball, balistycznego odpowiednika M8) | [Carlucci] s. 260, zad. 25; [DTIC-M33] |

Uwagi:
- [TM43] przy M8 wymienia jako broń tylko karabiny maszynowe M2 i M85 (wersja z 1994 r.); powiązanie z M107
  daje [TM-M107]. W pracy cytować oba.
- [TM-M107] podaje dla M107 tylko ogólne dane dla „standardowego pocisku 660 gr”: prędkość wylotowa ok. 2800 ft/s
  (853 m/s), energia 11 500 ft·lbf, zasięg skuteczny 2000 yd (WP 0002 00, s. 0002 00-6). Do prędkości startowej
  w symulacji można przyjąć 853–887 m/s.
- L_eff = 0.0406 m dla HardSteel (7850 kg/m³) i średnicy 12,7 mm.
- Średnica 12,7 mm (decyzja z 16.12.2026): przyjęto kaliber nominalny, bo w lufie pocisk zostaje wciśnięty w gwint
  i jego przekrój leży między średnicą pól (12,66 mm) a bruzd (12,93 mm) [CIP-50]. Pole przekroju przy 12,7 mm jest
  o ok. 4 % mniejsze niż przy 12,93 mm. W pracy trzeba to jednym zdaniem zaznaczyć. Pozostałe profile w tabeli mają
  rzeczywiste średnice pocisków (np. 5,69 mm, 7,82 mm, 9,02 mm), więc albo ujednolicić je według tej samej zasady,
  albo opisać, dlaczego .50 jest wyjątkiem.
- Mk 211 Mod 0 (671 gr, [TM43] s. 9-47) też jest dopuszczony do M107, ale to pocisk wieloczęściowy
  (płaszcz mosiężny, korpus stalowy, rdzeń wolframowy, ładunek zapalający i wybuchowy), więc nie da się go opisać
  jednym materiałem.

Sprawdzenie masy M2 AP (wcześniejszy profil):

- Karta „Cartridge, Caliber .50, Ball, Armor Piercing, M2” jest w [TM43] na s. 9-15 (strony 9-x bez zmian od wydania
  z 29.04.1994). Karta podaje masę całego naboju 1812 gr (117,4 g), proch WC 860 (235 gr) i prędkość 2810 ft/s
  (856 m/s) 78 ft od wylotu lufy. **Masy samego pocisku na tej karcie nie ma.**
- W rozdziale 9 masę pocisku podają tylko niektóre karty, np. M8 API: 622,5 gr (s. 9-19), M20 API-T: 619 gr (s. 9-25).
- 706,7 gr (45,8 g) pochodzi ze strony [inetres]. Strona nie podaje źródła przy tej wartości; w ogólnej liście źródeł
  wymienia [TM43] i TM 9-1305-201-20&P. Wartość jest spójna z opisami historycznymi (rdzeń / pocisk ok. 710 gr),
  ale pierwotnego dokumentu nie znaleziono.

### Średnica .50 BMG: brak w SAAMI, jest w C.I.P.

- .50 BMG nie jest skodyfikowany przez SAAMI: nie ma go w spisie rysunków ani w tabeli ciśnień i prędkości
  [SAAMI-Z299.4] (wersja 2025).
- C.I.P., karta „50 Browning” (TAB. I, alternatywna nazwa 12,7 x 99, data 31.05.1995, rewizja 26.05.2010):
  średnica pocisku G1 = **12,98 mm**; lufa: pola F = 12,66 mm, bruzdy Z = 12,93 mm; Pmax = 3700 bar [CIP-50].
- W profilu przyjęto ostatecznie kaliber nominalny 12,7 mm (uzasadnienie przy profilu M8 API). Kopia karty C.I.P.
  pochodzi z serwisu zewnętrznego (tiropratico.com), nie ze strony C.I.P.

### Średnica 9 mm Luger: potwierdzona w SAAMI

- [SAAMI-Z299.3], rysunek „9mm Luger / 9mm Luger +P”, s. 24 (wydany 29.05.1979, zmieniony 23.06.2021):
  maksymalna średnica pocisku **0,3555 −0,0030 in (9,030 −0,076 mm)**, czyli 8,95–9,03 mm; lufa: pola 0,346 in
  (8,79 mm), bruzdy 0,355 in (9,02 mm).
- Obecne 9,02 mm to średnica bruzd lufy i jednocześnie typowa wartość nominalna pocisku. Mieści się w tolerancji,
  można zostawić. Dokładnie według rysunku byłoby 9,03 mm (wymiar maksymalny).

### Piekutowski i in. 1999 a dane w testach (`Tests/Validation/Piekutowski1999Data.h`)

Porównanie z oryginałem (PDF w `Prace_naukowe/Piekutowski`):

- zgodne: numery strzałów, prędkości, głębokości i masy wszystkich 20 strzałów z tab. 1 i 14 z tab. 2;
  średnica 7,11 mm i długość 71,12 mm (rys. 1: trzon L = 59,3 mm + nos l = 11,8 mm, 3 CRH); gęstości prętów
  7830 / 7890 kg/m³; granice plastyczności 1140 MPa (VAR 4340, Rc 38) i 1720 MPa (AerMet 100, Rc 53);
  cel 6061-T6511, średnica 254 mm, gęstość 2710 kg/m³; opisy zachowania prętów w poszczególnych przedziałach
  prędkości (s. 725–726 i 732),
- **do poprawy w komentarzu albo w danych:** strzał 4-1844 (1817 m/s, 462 mm) nie należy do zakresu rys. 5.
  Autorzy podają, że dane z rys. 5 obejmują P/L od 0,82 do 6,36 (s. 731); 6,36 = 452 / 71,12, czyli rys. 5 kończy się
  na strzale 4-1843 (1786 m/s). Dla 4-1844 P/L = 6,50. Komentarz „the range of the paper's Fig. 5” jest więc nieścisły.
  Komentarz poprawiono 16.12.2026 (strzał zostaje jako dodatkowy punkt z flagą `bCurvedChannel`); jeśli ma
  być dokładnie jak na rys. 5, trzeba go usunąć z zestawu sztywnego,
- moduł Younga prętów (205 / 194 GPa) nie pochodzi z artykułu (w kodzie jest to zaznaczone); jeśli pojawi się w pracy,
  potrzebne jest osobne źródło,
- artykuł nie podaje modułu Younga ani dynamicznej granicy plastyczności aluminium; jego model używa Y = 276 MPa
  (quasi-statycznie) i stałych A = 5,04, B = 0,983, C = 0,940 z modelu rozszerzania wnęki. Nasze testy biorą
  Y = 0,42 GPa z [R] — w kodzie jest to opisane, w pracy warto to jednym zdaniem wyjaśnić,
- cel w artykule to 6061-T6511 (pręt wyciskany), a dopasowanie R_t w [R] jest dla 6061-T651 (płyta). Oba stany mają
  te same nominalne własności; w pracy wystarczy krótka uwaga,
- wszystkie pręty miały przy uderzeniu niewielkie odchylenie od osi strzału (pochylenie i odchylenie do kilku stopni,
  tab. 1–2); model zakłada uderzenie prostopadłe,
- HardSteel (VAR 4340, 1,14 GPa): artykuł potwierdza tę wartość (dopisany w tabeli materiałów jako drugie źródło);
  gęstość podaje 7830 kg/m³ (w tabeli materiałów zostaje 7850 z [R]).

### Nadal otwarte

Materiały (ważne):
- Tungsten: ujednolicić gęstość i opis (17 300 z [R] albo 17 000 z D170),
- Lead: wydanie i strona Callistera albo inne źródło pierwotne; sprawdzić gęstość z Goodfellow.

Profile (niepilne, profile są tylko przykładami):
- konstrukcja Scenar 250 gr: Lapua podaje płaszcz z tombaku i rdzeń ołowiowo-antymonowy dla wersji 300 gr (GB528);
  dla 250 gr (GB488) nie znaleziono specyfikacji,
- materiał rdzenia M8 API: [TM43] go nie podaje; założono stalowy rdzeń (HardSteel),
- zaktualizować asset `DA_50_BMG_AP` w edytorze (Caliber 0.0127, EffectiveLength 0.0406; ewentualnie nazwa
  assetu, bo profil to już nie AP). Używa go test `FumTwo.Functional.Perforation.ThinPlate`.

## Źródła

- [R] Rosenberg Z., Dekel E., Terminal Ballistics, Springer-Verlag, Berlin, Heidelberg 2012.
- [Carlucci] Carlucci D.E., Jacobson S.S., Ballistics: Theory and Design of Guns and Ammunition, wyd. 3, CRC Press, Boca Raton 2018.
- [ARL-M855] Silton S.I., Howell B.E., Aerodynamic and Flight Dynamic Characteristics of 5.56-mm Ammunition: M855, ARL-TR-5182, U.S. Army Research Laboratory, 2010. https://apps.dtic.mil/sti/tr/pdf/ADA530895.pdf
- [TM43] TM 43-0001-27, Army Ammunition Data Sheets: Small Caliber Ammunition, Department of the Army, 1994 (ze zmianami do Change 7, 2004). Kopia: https://bulletpicker.com/pdf/TM-43-0001-27.pdf
- [TM-M107] TM 9-1005-239-10, Operator's Manual: Long Range Sniper Rifle (LRSR), Caliber .50, M107, Department of the Army, 15.05.2004. Kopia: https://archive.org/download/MManuals/UsArmyTm9-1005-239-10LrsrM107SniperRifle2004.pdf (jest nowsze wydanie z 29.11.2010; listę amunicji warto w nim potwierdzić, jeśli będzie dostępne)
- [inetres] Ballistic data for .50 Browning ammunition (zestawienie powołujące się na TM 43-0001-27 i TM 9-1305-201-20&P). https://inetres.com/gp/military/infantry/mg/50_ammo.html
- [CIP-50] C.I.P., 50 Browning, TAB. I (31.05.1995, rew. 26.05.2010). Kopia: https://tiropratico.com/CIP/Commission Internationale Permanente/50bmg.pdf
- [SAAMI-Z299.3] SAAMI Z299.3-2022, Voluntary Industry Performance Standards for Pressure and Velocity of Centerfire Pistol and Revolver Ammunition for the Use of Commercial Manufacturers, zatw. 13.12.2022. https://saami.org/wp-content/uploads/2025/05/SAAMI-Z299.3-2022-Centerfire-Pistol-Revolver-Approved-12-13-2022.pdf
- [SAAMI-Z299.4] SAAMI Z299.4-2025, Voluntary Industry Performance Standards for Pressure and Velocity of Centerfire Rifle Ammunition for the Use of Commercial Manufacturers, zatw. 10.02.2025. https://saami.org/wp-content/uploads/2025/02/SAAMI-Z299.4-CFR-2025-Centerfire-Rifle-Approved-2-10-2025.pdf
- [Piekutowski1999] Piekutowski A.J., Forrestal M.J., Poormon K.L., Warren T.L., Penetration of 6061-T6511 aluminum targets by ogive-nose steel projectiles with striking velocities between 0.5 and 3.0 km/s, International Journal of Impact Engineering 23 (1999) 723–734. DOI 10.1016/S0734-743X(99)00117-7
- [DTIC-M33] raport DTIC ADA219106 (caliber .50 API M8 / Ball M33). https://apps.dtic.mil/sti/pdfs/ADA219106.pdf
- [Lapua-GB488] Lapua, .338 Lapua Mag. Scenar 16.2 g (250 gr), karta produktu 4318017 (tabela prędkości). https://lapua.com/product/338-lapua-mag-tactical-target-cartridge-scenar-162g-250gr-4318017
- [Federal-AE9] Federal Premium, American Eagle 9mm Luger 124 gr FMJ (tabela prędkości). https://le.vistaoutdoor.com/ammunition/federal/handgun/details.aspx?id=93
- [ASM-6061] ASM Aerospace Specification Metals, Aluminum 6061-T6; 6061-T651 (karta materiałowa). https://www.aerospacemetals.com/wp-content/uploads/2023/06/Aluminum-6061-T6-6061-T651.pdf
- [ASM-Ti64] ASM Aerospace Specification Metals, Titanium Ti-6Al-4V (Grade 5), Annealed (karta materiałowa). https://www.aerospacemetals.com/wp-content/uploads/2023/07/Titanium-Ti-6Al-4V-Grade-5-Annealed.pdf
- [Plansee-D170] Plansee, Densimet D170 (stop ciężki wolframu), karta w serwisie Matmatch. https://matmatch.com/materials/plana133-densimet-170-tungsten-heavy-alloy-d170-
- [CDA-C10100] Copper Development Association, alloy C10100. https://alloys.copper.org/alloy/C10100
- [CDA-C26000] Copper Development Association, alloy C26000. https://alloys.copper.org/alloy/C26000
- [ASTM-B927] / [Concast] Wieland Concast, karta C26000 (właściwości wg ASTM B927/B927M-23). https://www.concast.com/c26000.php
- [Callister] Callister W.D., Materials Science and Engineering: An Introduction, Wiley (wartości dla ołowiu; wydanie i strona do uzupełnienia). Cytat wtórny: Princeton MAE 324, hasło „Lead”. https://www.princeton.edu/~maelabs/mae324/glos324/lead.htm
- [Goodfellow] Goodfellow, Lead – material page (gęstość).

Przy źródłach internetowych w bibliografii pracy trzeba dopisać datę dostępu.
