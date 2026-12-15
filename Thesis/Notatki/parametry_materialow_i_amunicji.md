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
| HardSteel | stal VAR 4340 | 1.14e9 | 200e9 | 7850 | [R] s. 107 (Y), s. 61 (E), s. 171 (ρ) |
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

## Profile amunicji (`UProjectileProfileDataAsset`)

Długość efektywna z równania L_eff = m / (π r² ρ_p), dla gęstości materiału pocisku z tabeli materiałów.
Pociski płaszczowe opisano jednym materiałem: tym, który stanowi większość masy (dla AP: stalowy rdzeń).

| Profil | Masa | Caliber [m] | Materiał pocisku | EffectiveLength [m] | AerodynamicCoefficient | Źródła |
|---|---|---|---|---|---|---|
| .338 Lapua Magnum, Scenar 250 gr (GB488) | 16,2 g | 0.00860 | Lead | 0.0246 | 0.26 | [Lapua-GB488] |
| 5,56×45 M855 | 4,04 g | 0.00569 | Lead (albo HardSteel: L_eff = 0.0202) | 0.0140 | 0.31 | [ARL-M855] |
| 7,62×51 M80 | 9,53 g (147 gr) | 0.00782 | Lead | 0.0175 | 0.32 | [Carlucci] s. 257 |
| .50 BMG M2 AP | 45,8 g (706,7 gr) | 0.01295 | HardSteel | 0.0443 | 0.29 | [TM43] (masa); [Carlucci] s. 260 (Cd) |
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
| .50 M2 AP | C_D = 0,2938 dla M33 Ball przy 3013 ft/s (Carlucci, zad. 25) | — | 0,29 |

.50 M2 AP: Cd przyjęto z M33 Ball. M33 zaprojektowano jako balistyczny odpowiednik M8 API [DTIC-M33],
a M2 AP i M8 API mają praktycznie takie same charakterystyki balistyczne [AAF-2001]. Trzeba to zaznaczyć w pracy.

## Do sprawdzenia

- masa M2 AP (706,7 gr): źródło wtórne powołujące się na TM 43-0001-27; sprawdzić w samym TM,
- średnice .50 BMG (12,95 mm) i 9 mm Luger (9,02 mm): wartości nominalne, potwierdzić w SAAMI / C.I.P.,
- konstrukcja Scenar 250 gr: Lapua podaje płaszcz z tombaku i rdzeń ołowiowo-antymonowy dla wersji 300 gr (GB528);
  dla 250 gr (GB488) nie znaleziono specyfikacji.

## Źródła

- [R] Rosenberg Z., Dekel E., Terminal Ballistics, Springer-Verlag, Berlin, Heidelberg 2012.
- [Carlucci] Carlucci D.E., Jacobson S.S., Ballistics: Theory and Design of Guns and Ammunition, wyd. 3, CRC Press, Boca Raton 2018.
- [ARL-M855] Silton S.I., Howell B.E., Aerodynamic and Flight Dynamic Characteristics of 5.56-mm Ammunition: M855, ARL-TR-5182, U.S. Army Research Laboratory, 2010. https://apps.dtic.mil/sti/tr/pdf/ADA530895.pdf
- [TM43] TM 43-0001-27, Army Ammunition Data Sheets: Small Caliber Ammunition, Department of the Army, 1994.
- [DTIC-M33] raport DTIC ADA219106 (caliber .50 API M8 / Ball M33). https://apps.dtic.mil/sti/pdfs/ADA219106.pdf
- [AAF-2001] AAF Manual 200-1 (Gun Harmonization), wzmianka o zgodności balistycznej M2 AP i M8 API.
- [Lapua-GB488] Lapua, .338 Lapua Mag. Scenar 16.2 g (250 gr), karta produktu 4318017 (tabela prędkości). https://lapua.com/product/338-lapua-mag-tactical-target-cartridge-scenar-162g-250gr-4318017
- [Federal-AE9] Federal Premium, American Eagle 9mm Luger 124 gr FMJ (tabela prędkości). https://le.vistaoutdoor.com/ammunition/federal/handgun/details.aspx?id=93
- [ASM-6061] ASM Aerospace Specification Metals, Aluminum 6061-T6; 6061-T651 (karta materiałowa).
- [ASM-Ti64] ASM Aerospace Specification Metals, Titanium Ti-6Al-4V (Grade 5), Annealed (karta materiałowa).
- [Plansee-D170] Plansee, Densimet D170 (stop ciężki wolframu), karta w serwisie Matmatch.
- [CDA-C10100] Copper Development Association, alloy C10100. https://alloys.copper.org/alloy/C10100
- [CDA-C26000] Copper Development Association, alloy C26000. https://alloys.copper.org/alloy/C26000
- [ASTM-B927] / [Concast] Wieland Concast, karta C26000 (właściwości wg ASTM B927/B927M-23). https://www.concast.com/c26000.php
- [Callister] Callister W.D., Materials Science and Engineering: An Introduction, Wiley (wartości dla ołowiu).
- [Goodfellow] Goodfellow, Lead – material page (gęstość).

Przy źródłach internetowych w bibliografii pracy trzeba dopisać datę dostępu.
