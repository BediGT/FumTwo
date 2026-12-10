# TODO – praca inżynierska (system balistyczny)

## Model i kod

- [ ] *(opcjonalnie)* Lokalna grubość H wzdłuż toru pocisku → wybór σr / Rt dla płyt (Rosenberg wzory 4.6–4.8).
- [ ] **Kryterium sztywny / odkształcalny** – kod (`RealSolver.cpp:35`, `RealProjectile.cpp:115`) uznaje pocisk za sztywny, gdy Yp > Rt (sztywne), niezależnie od prędkości. Rosenberg (rozdz. 3.9, s. 106–107, wzory 3.35–3.37, model Rosenberg & Dekel 2010b) podaje próg zależny od prędkości: pocisk sztywny dla V < Vd, Vd = √((Yp − Δ) / (b·ρt)), Δ = (Rt − 4Yt)/2 dla nosa ostrołukowego (Rt sztywne, wzór 3.9), b = 0,15 (ostrołuk). Zweryfikowane eksperymentalnie (Piekutowski 1999: Vd 1,57/1,98 km/s przewidziane vs 1,58/1,92 zmierzone). Obecne kryterium jest znacznie ostrzejsze – np. pręt stalowy Yp = 1,14 GPa w aluminium 6061 jest wg książki sztywny do 1,57 km/s, a w kodzie zawsze odkształcalny. Do wdrożenia. Przed wdrożeniem przeczytać samodzielnie Rosenberg rozdz. 3.9 (s. 100–107, zwł. 106–107).

  Propozycja (do zastąpienia warunku `Yp > RigidResistance` w obu miejscach; `SpeedMs` – prędkość w m/s):
  ```cpp
  // Rosenberg & Dekel (2012), wzory 3.36–3.37b (nos ostrołukowy)
  const double Delta = (Target->GetRigidResistance() - 4.0 * Target->GetMaterial()->YieldStrength) * 0.5;
  constexpr double NoseFactorB = 0.15; // ostrołuk, spójne z Φ = 1,15
  const double DeformSpeedSq = (ProjYieldStrength - Delta) / (NoseFactorB * Target->GetDensity());
  const bool bIsRigid = DeformSpeedSq > 0.0 && FMath::Square(SpeedMs) < DeformSpeedSq;
  ```
  Ograniczenia do opisu: wzór wyprowadzony dla długich prętów; założone boczne wsparcie celu H_lat = 3Yt.
- [ ] **Bilans energii w gałęzi odkształcalnej** – utrata HP komórki i utrata energii kinetycznej pocisku liczone są różnymi wzorami (nie bilansują się). Opisać lub ujednolicić.
- [ ] **Wielkość komórki zakłada skalę aktora 1** (`Math::InstanceSize`).
- [ ] **Powtarzalny test wydajności** – aktor-benchmark strzelający stałą serią pocisków (te same kierunki, czasy, profil) w cele o rosnącej liczbie instancji (np. 5×50×50, 10×100×100); uruchamiany w Standalone, VSync wyłączony (`r.VSync 0`, `t.MaxFPS 0`), stała rozdzielczość i kamera, rozgrzewka przed pomiarem. Pomiar czasów klatek: `csvprofile start/stop` (CSV w `Saved/Profiling`) lub Unreal Insights; raportować średni FPS i 1% low. Telemetrię pocisku (CSV) wyłączać na czas testu. Sprawdzić przy okazji, czy zniszczone (przeskalowane do zera) komórki generują overlapy.
- [ ] **Walidacja balistyki zewnętrznej** – telemetria `Saved/Telemetry/*.csv` (prędkość w czasie): porównać z rozwiązaniem analitycznym lotu z oporem kwadratowym bez grawitacji, v(t) = v0 / (1 + k·v0·t), k = ρ·Cd·A / (2m); wykres do pracy.
- [ ] **Walidacja balistyki końcowej** – przebicia dla różnych par pocisk/materiał, porównanie z wartościami z Rosenberga.

### Zrobione
- [x] Współczynnik kształtu nosa Φ = 1,15 (ostrołuk, Rosenberg wzór 3.9, s. 57); założenie: brak wyrywania czopa (plugging).
- [x] Grawitacja włączona w `ARealProjectile` (`ProjectileGravityScale = 1`).
- [x] Rykoszet sprawdzony jakościowo: pocisk ołowiany rykoszetuje łatwiej niż stalowy, tor po odbiciu prawie równoległy do powierzchni (zgodnie z Goldsmith s. 339).
- [x] Rykoszet: prędkość normalna po odbiciu v_n = min(|v_n,in|, Y_p / √(ρ_p E_p)) – Goldsmith (1999), IJIE 22, wzory 10.3–10.4, s. 339 (energia sprężysta zmagazynowana w pocisku); składowa styczna bez zmian. Kontrola rzędu wielkości: Wu, Tao, Xue (2022), *Appl. Sci.* 12:4692, e = 0,2.

## Przyjęte uproszczenia (do sekcji „Założenia upraszczające”)

- Brak krateru / wgniecenia przy braku penetracji (V < Vc) – pocisk odkształcalny ulega zniszczeniu, komórka bez strat. Możliwe rozszerzenie: decal na powierzchni.
- Rykoszet pocisku sztywnego: wzór 7.2 Rosenberga z podstawieniem U = 0 (nie jest to osobny wzór ze źródła).
- Prędkość po rykoszecie (Goldsmith 10.3): wzór wyprowadzony dla celu nieodkształcalnego i bez tarcia oraz dla pocisku odkształcającego się w całości; pominięty mnożnik c₁ (Goldsmith: rzeczywiste odbicie nieco większe), hamowanie składowej stycznej przez krater (Goldsmith s. 340) i obrót pocisku (Wu i in. 2022). Wzór stosowany także dla pocisków sztywnych.
- Wzór 5.16 (Rt dla pocisku odkształcalnego) wyznaczony dla stali (E = 200 GPa), stosowany do wszystkich materiałów.
- Jeden kształt nosa (Φ = 1,15) dla wszystkich pocisków.
- Po rykoszecie pocisk odsuwany o 1 cm (rozmiar komórki) wzdłuż normalnej – zabezpieczenie numeryczne przed ponownym wykryciem tego samego kontaktu w kolejnej klatce, nie element modelu fizycznego.
- Opór Rt dla płyt o skończonej grubości – każda komórka traktowana jak ośrodek półnieskończony (zawyżona odporność cienkich płyt ok. 2,5–3×, Rosenberg s. 117–120); w zamian model niezależny od kształtu celu.
- Model Alekseevskiego-Tate'a: ostry próg sztywny/odkształcalny, Yp jako słaby parametr modelu (Rosenberg s. 170, 178).

## Tekst pracy (`Thesis/`)

- [ ] Rozdział 1 – Wstęp i cel pracy (pusty).
- [ ] Rozdział 2 – Część analityczna: istniejące rozwiązania (np. Chaos Destruction, systemy penetracji w grach), wymagania (pusty).
- [ ] Rozdział 3 – dopisać implementację (architektura, solver, komórki), sekcję założeń upraszczających, wyniki i wydajność.
- [ ] W tekście 3.1: potwierdzić opis grawitacji po zmianie w kodzie; we wzorze 3.11 `E` → `E_t`; podać wartość Φ.
- [ ] Rozdział 4 – opis wykorzystania GenAI (Claude).
- [ ] Zakończenie / wnioski.
- [ ] Bibliografia – na razie 2 pozycje; dodać Goldsmith (1999) i Wu, Tao, Xue (2022).
- [ ] `main.tex`: definicja listingu JavaScript z szablonu → styl dla C++.
