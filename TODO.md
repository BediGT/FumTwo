# TODO – praca inżynierska (system balistyczny)

## Model i kod

- [ ] *(opcjonalnie)* Lokalna grubość H wzdłuż toru pocisku → wybór σr / Rt dla płyt (Rosenberg wzory 4.6–4.8).
- [ ] **Zbudować i przetestować zmiany z 12.12** – próg Vd (stal w stal: ~700 m/s sztywny, ~900 m/s odkształcalny; ołów w stal zawsze odkształcalny), sfera kolizji o promieniu kalibru, usuwanie komórek < 1% HP. Blueprinty pocisków: komponent Static Mesh zniknął – dodać mesh jako dziecko sfery (bez kolizji) tam, gdzie pocisk ma być widoczny; sprawdzić rozmiar sfery w pociskach z gry (domyślnie r = 2,5 cm).
- [ ] **Scalenie zmian z gałęzi `FumTwo` do `Thesis`** (m.in. menu), żeby ładowanie poziomów działało przed dodaniem mapy demonstracyjnej.
- [ ] **Mapa demonstracyjna** – poziom z celami z kilku materiałów i możliwością strzelania różnymi profilami amunicji, tak aby działanie systemu dało się sprawdzić bez znajomości kodu.
- [ ] **Testy funkcjonalne / integracyjne** (Functional Tests, `AFunctionalTest` na mapie testowej): strzał prostopadły, brak penetracji poniżej Vc, rykoszet, wielokrotne trafienie, promień sfery kolizji. Wymaga zależności `FunctionalTesting` i drobnych akcesorów w `ARealTarget` / `ARealProjectile`.
- [ ] **Mesh w Blueprintach pocisków** – po zamianie na sferę kolizji pociski są niewidoczne; dodać mesh jako dziecko sfery (bez kolizji).
- [ ] **Przegląd danych w data assetach** – jednostki (Pa, kg/m³, m), rząd wielkości, `EffectiveLength` z masy pocisku (wzór 3.4), materiały poza zakresem Yt 0,05–0,8 GPa.
- [ ] **Źródła parametrów materiałów** – wartości w `RealMaterialDataAsset` powinny być dynamiczną granicą plastyczności przy dużych odkształceniach (Rosenberg s. 56), nie tabelaryczną statyczną; znaleźć wiarygodne źródła i zestawić tabelę materiałów ze źródłami.
- [ ] **Powtarzalny test wydajności** – aktor-benchmark strzelający stałą serią pocisków (te same kierunki, czasy, profil) w cele o rosnącej liczbie instancji (np. 5×50×50, 10×100×100); uruchamiany w Standalone, VSync wyłączony (`r.VSync 0`, `t.MaxFPS 0`), stała rozdzielczość i kamera, rozgrzewka przed pomiarem. Pomiar czasów klatek: `csvprofile start/stop` (CSV w `Saved/Profiling`) lub Unreal Insights; raportować średni FPS i 1% low. Telemetrię pocisku (CSV) wyłączać na czas testu. Sprawdzić przy okazji, czy zniszczone (przeskalowane do zera) komórki generują overlapy.
- [ ] **Walidacja balistyki zewnętrznej** – telemetria `Saved/Telemetry/*.csv` (prędkość w czasie): porównać z rozwiązaniem analitycznym lotu z oporem kwadratowym bez grawitacji, v(t) = v0 / (1 + k·v0·t), k = ρ·Cd·A / (2m); wykres do pracy.
- [ ] **Walidacja balistyki końcowej** – przebicia dla różnych par pocisk/materiał, porównanie z wartościami z Rosenberga.

### Zrobione
- [x] Współczynnik kształtu nosa Φ = 1,15 (ostrołuk, Rosenberg wzór 3.9, s. 57); założenie: brak wyrywania czopa (plugging).
- [x] Grawitacja włączona w `ARealProjectile` (`ProjectileGravityScale = 1`).
- [x] Krok całkowania modelu AT zmniejszony do 1e-7 s (wcześniej 1e-5 s ≈ 2–3 kroki Eulera na komórkę 1 cm). Do pracy: test zbieżności (ta sama symulacja dla 1e-5, 1e-6, 1e-7).
- [x] Gęstość powietrza 1,225 kg/m³ (atmosfera standardowa ISA, 15 °C).
- [x] Testy jednostkowe (UE Automation Tests, `Source/FumTwo/Tests`, `FumTwo.Unit.*`, 22 testy): Rt i Vd względem wartości z Rosenberga (s. 58, 107, 178), prędkość wnikania, model AT (przypadki analityczne, zbieżność kroku), objętość przecięcia (także częściowa, błąd < 0,2% przekroju), rykoszet, `Solve` z atrapą celu (bilans energii, model usuniętej objętości, zatrzymanie w komórce), energia kinetyczna, opór powietrza względem rozwiązania analitycznego.
- [x] Dane kolizji sprawdzone logiem diagnostycznym: wszystkie overlapy pocisku z celem mają dane sweepu (indeks komórki, punkt i normalna), także przy rykoszetach.
- [x] Pocisk z Yp ≥ Rt (odkształcalne) zawsze sztywny (`IsRigid`) – model AT stosowany tylko dla Yp < Rt, zgodnie z Rosenberg s. 170–171.
- [x] Kryterium sztywny / odkształcalny: prędkość progowa Vd = √((Yp − Δ)/(b·ρt)), Δ = (Rt − 4Yt)/2, b = 0,15 (ostrołuk) – Rosenberg rozdz. 3.9, s. 106–107, wzory 3.35–3.37b (Rosenberg & Dekel 2010b); `FRealSolver::IsRigid`, wspólne dla penetracji i rykoszetu, liczone przy każdym kontakcie z aktualną prędkością.
- [x] Kolizja pocisku: sfera o promieniu kalibru (`SetCollisionRadius`) zamiast static mesha – przekrój sweepu = kaliber, niezależnie od orientacji.
- [x] Gałąź sztywna – model usuniętej objętości: opór komórki = min(HP, HP₀ · V_przecięcia/V_komórki); spójne z gałęzią odkształcalną.
- [x] Gałąź odkształcalna – model usuniętej objętości: ubytek HP = min(HP, HP₀ · V_przecięcia/V_komórki · P/P_max), HP₀ = Rt·V_komórki (`GetInitialInstanceHP`). Wcześniej odejmowany był ułamek aktualnego HP, co dawało wykładniczy zanik i komórki praktycznie nie znikały.
- [x] Komórki celu usuwane poniżej 1% początkowego HP (próg numeryczny, `InstanceDestroyThreshold`).
- [x] Rykoszet sprawdzony jakościowo: pocisk ołowiany rykoszetuje łatwiej niż stalowy, tor po odbiciu prawie równoległy do powierzchni (zgodnie z Goldsmith s. 339).
- [x] Rykoszet: prędkość normalna po odbiciu v_n = min(|v_n,in|, Y_p / √(ρ_p E_p)) – Goldsmith (1999), IJIE 22, wzory 10.3–10.4, s. 339 (energia sprężysta zmagazynowana w pocisku); składowa styczna bez zmian. Kontrola rzędu wielkości: Wu, Tao, Xue (2022), *Appl. Sci.* 12:4692, e = 0,2.

## Przyjęte uproszczenia (do sekcji „Założenia upraszczające”)

- Brak krateru / wgniecenia przy braku penetracji (V < Vc) – pocisk odkształcalny ulega zniszczeniu, komórka bez strat. Możliwe rozszerzenie: decal na powierzchni.
- Rykoszet pocisku sztywnego: wzór 7.2 Rosenberga z podstawieniem U = 0 (nie jest to osobny wzór ze źródła).
- Prędkość po rykoszecie (Goldsmith 10.3): wzór wyprowadzony dla celu nieodkształcalnego i bez tarcia oraz dla pocisku odkształcającego się w całości; pominięty mnożnik c₁ (Goldsmith: rzeczywiste odbicie nieco większe), hamowanie składowej stycznej przez krater (Goldsmith s. 340) i obrót pocisku (Wu i in. 2022). Wzór stosowany także dla pocisków sztywnych.
- Wzór 5.16 (Rt dla pocisku odkształcalnego) wyznaczony dla stali (E = 200 GPa), stosowany do wszystkich materiałów.
- Jeden kształt nosa (Φ = 1,15) dla wszystkich pocisków.
- Po rykoszecie pocisk odsuwany o 1 cm (rozmiar komórki) wzdłuż normalnej – zabezpieczenie numeryczne przed ponownym wykryciem tego samego kontaktu w kolejnej klatce, nie element modelu fizycznego.
- Bilans energii w gałęzi odkształcalnej: HP komórki to energia potrzebna do usunięcia jej materiału (HP₀ = Rt·V_komórki). W gałęzi odkształcalnej ubytek HP liczony jest z objętości wybitej przez pocisk (krater πr²·P: HP · V_przecięcia/V_komórki · P/P_max), czyli odpowiada energii potrzebnej do usunięcia tej objętości – a nie energii utraconej przez pocisk. Różnica między utratą energii pocisku a ubytkiem HP to energia unoszona przez erodowany materiał pocisku (odłamki, ciepło), której model nie śledzi – zgodnie z modelem AT (dL/dt = −(V − U)).
- HP komórki wyrażone w Rt dla pocisku sztywnego (HP₀ = Rt·V_komórki) – w gałęzi odkształcalnej Rt się skraca (liczy się tylko ułamek wybitej objętości), a jednolita jednostka pozwala obu typom trafień korzystać z tego samego stanu komórki. Model AT używa przy penetracji Rt dla pocisku odkształcalnego (wzór 5.16).
- Model usuniętej objętości: HP komórki = energia potrzebna do usunięcia pozostałego materiału (Rt · V_pozostała); komórka nie pamięta, gdzie było uszkodzenie – każdy strzał zakłada nienaruszony materiał na swojej drodze, więc dwa strzały w ten sam otwór usuwają materiał podwójnie (ograniczenie rozdzielczości komórki 1 cm).
- Wymiary komórki (1 cm) zakładają skalę aktora celu równą 1.
- Dla Yp ≥ Rt (odkształcalne) pocisk traktowany jako sztywny niezależnie od prędkości – zakres pośredni (odkształcenie bez erozji, Rosenberg s. 170–171; spadek penetracji powyżej Vd, rys. 3.46) nie jest modelowany, więc dla mocnych pocisków w miękkich celach powyżej Vd penetracja jest zawyżona.
- Brak zmiany toru pocisku w celu (odchylenie, koziołkowanie) – po przebiciu pocisk zachowuje kierunek.
- Rykoszet nie uszkadza komórki (w rzeczywistości długi, płytki krater – Rosenberg s. 262).
- Stały współczynnik oporu aerodynamicznego Cd (w rzeczywistości zależny od liczby Macha, krzywe G1/G7 – Carlucci & Jacobson, *Ballistics: Theory and Design of Guns and Ammunition*). Kierunek rozwoju: Cd(Ma).
- Parametry wytrzymałościowe celu: wzory na Rt dopasowane dla stali i aluminium (Yt 0,05–0,8 GPa); założono, że pozostałe metale zachowują się podobnie.
- Pocisk jednorodny – jeden materiał i długość efektywna, bez płaszcza i rdzenia. Model (pręt długi, wzory Rosenberga) najlepiej odpowiada pociskom podkalibrowym (penetratory APFSDS, strzałki np. Steyr IWS 2000); typowe pociski karabinowe są krótkie i złożone.
- Krater ma średnicę pocisku – rozpłaszczanie (mushrooming) pocisku odkształcalnego pominięte.
- Opór Rt dla płyt o skończonej grubości – każda komórka traktowana jak ośrodek półnieskończony (zawyżona odporność cienkich płyt ok. 2,5–3×, Rosenberg s. 117–120); w zamian model niezależny od kształtu celu.
- Model Alekseevskiego-Tate'a: Yp jako słaby parametr modelu (Rosenberg s. 170, 178).
- Próg Vd wyprowadzony dla długich prętów (pociski są krótsze); założone boczne wsparcie celu H_lat = 3Yt i uśredniony opór R_eff (Rosenberg s. 106).
- Kolizja pocisku jako sfera o średnicy kalibru – długość pocisku uwzględniona w modelu fizycznym (`Length`), nie w geometrii kolizji.
- Komórka usuwana poniżej 1% początkowej wytrzymałości (próg numeryczny); komórki częściowo trafione na krawędzi otworu pozostają (rozdzielczość siatki 1 cm vs kaliber).

## Tekst pracy (`Thesis/`)

- [ ] Rozdział 1 – Wstęp i cel pracy (pusty).
- [ ] Rozdział 2 – Część analityczna: istniejące rozwiązania (np. Chaos Destruction, systemy penetracji w grach), wymagania (pusty).
- [ ] Rozdział 3 – dopisać implementację (architektura, solver, komórki), sekcję założeń upraszczających, wyniki i wydajność.
- [ ] W tekście 3.1: potwierdzić opis grawitacji po zmianie w kodzie; we wzorze 3.11 `E` → `E_t`; podać wartość Φ.
- [ ] Rozdział 4 – opis wykorzystania GenAI (Claude).
- [ ] Zakończenie / wnioski.
- [ ] Bibliografia – na razie 2 pozycje; dodać Goldsmith (1999) i Wu, Tao, Xue (2022).
- [ ] `main.tex`: definicja listingu JavaScript z szablonu → styl dla C++.
