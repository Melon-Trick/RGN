# STREAM-001 â€” Estimations Ground, 14 septembre 2026

La rÃ©fÃ©rence `cd3844e1` contient le contrat de projection corrigÃ©, sa rÃ©gression
nativement rouge/verte et le dÃ©coupage requis pour une configuration CMake propre.
L'ancienne rÃ©fÃ©rence `22556a5a` reste conservÃ©e pour reproduire le dÃ©faut de projection.

Le candidat Ã©vite le tableau temporaire de `PathPoint` pour les estimations sans
lien de traversÃ©e. Il accumule le coÃ»t dans le mÃªme ordre, applique la mÃªme rÃ¨gle
de dÃ©duplication et conserve le mÃªme endpoint. Les estimations avec actions gardent
l'extraction dÃ©taillÃ©e et ses contrÃ´les. Les chemins matÃ©rialisÃ©s ne changent pas.
Les buffers de corridor et de funnel ne sont pas supprimÃ©s.

## RÃ©sultats et limite bloquante

- **87 tests natifs par version**, puis **21 contrats de benchmark** conformes.
  Les **21 benchmarks** passent aussi leurs huit sÃ©ries avec contrÃ´les de
  rÃ©fÃ©rence ; les mÃ©triques fonctionnelles et de ressources sont conformes.
- **29 routes sÃ©rialisÃ©es identiques**, 2 199 314 octets ; mÃªme SHA-256 que le
  contrat de projection corrigÃ© du 11 septembre.
- Streaming, 32 recherches sur 250 000 triangles : mÃ©diane **287,4745 â†’
  277,239 ms**, soit **âˆ’3,56 %** sur cette sÃ©rie. Maximum candidat **312,886 ms**,
  huit mesures sur huit sous le plafond inchangÃ© de 320 ms. Ce petit gain
  mesurÃ© n'est pas une garantie p95/p99 ni un gain universel.
- **Memcheck sans erreur ni fuite** sur les deux probes natifs :
  **848 548 â†’ 737 997 allocations**, soit **110 551 Ã©vitÃ©es** ;
  **28 953 920 octets allouÃ©s cumulÃ©s Ã©vitÃ©s**. Les routes instrumentÃ©es sont
  identiques entre elles ; leur empreinte n'est pas comparÃ©e au mode natif.
- Format des trois fichiers modifiÃ©s conforme ; clang-tidy des deux unitÃ©s
  modifiÃ©es sans diagnostic propre au dÃ©pÃ´t.

![Mesures du streaming](streaming-timings.png)

**La campagne globale reste en Ã©chec** : les contrÃ´les fonctionnels des 20
scÃ©narios d'Ã©vitement passent, mais `bounded-wall-pressure-64` mesure
51,181 â†’ 59,626 ms, au-delÃ  des 56,299 ms autorisÃ©es. Les deux exÃ©cutables
d'Ã©vitement sont **strictement identiques** (SHA-256
`f364301c11d52bcbb5eece744ff1453f981cce4d6e93e252fb00bd185189fc5a`).
Cette identitÃ© exclut une diffÃ©rence du programme mesurÃ© ; elle ne transforme
pas le chronomÃ©trage refusÃ© en succÃ¨s. La cause systÃ¨me reste Ã  caractÃ©riser
dans REG-002. Aucun seuil n'est changÃ© et aucune relance sÃ©lective favorable
ne remplace cet Ã©chec.

[Campagne complÃ¨te, y compris l'Ã©chec](regression.json.gz) Â·
[Tests rÃ©fÃ©rence](functional-reference.xml.gz) Â· [Tests candidat](functional-candidate.xml.gz) Â·
[Contrats](benchmark-contracts.xml.gz) Â· [Mesures streaming](streaming-comparison.json) Â·
[Memcheck](memcheck.json) Â· [Catalogues](catalogs.json.gz) Â· [Diagnostic](catalog-diagnostic.json).

## Ã‰checs conservÃ©s

- [DÃ©marrage du worktree](worktree-startup-failure.json.gz) : Git WSL ne pouvait
  pas rÃ©soudre le chemin Windows absolu du fichier `.git`. Le lien relatif est
  vÃ©rifiÃ© avec les deux Git ; aucune conversion du format commun du dÃ©pÃ´t.
- [Test historique Ground](zero-cost-failure.xml.gz) et
  [campagne arrÃªtÃ©e](zero-cost-failure.json.gz) : trois projections ponctuelles
  avaient un coÃ»t infini. `PathEstimate` initialise son coÃ»t Ã  l'infini, tandis
  que l'ancien `Path` vide portait zÃ©ro. Initialiser explicitement ce coÃ»t
  prÃ©serve les rÃ©sultats ponctuels et les rÃ©sultats vides. Le test existant
  n'a Ã©tÃ© ni modifiÃ© ni dÃ©sactivÃ©.

## Provenance et rejeu

[Empreintes des sources](source-validation.json) : la campagne mesure le diff
du candidat sur `cd3844e1`, avant son commit. Les empreintes normalisent les fins
de ligne en LF ; le commit contenant ce rapport fournit le diff exact.
Configuration : WSL Ubuntu ARM64, GCC 13.3, Release, Ground/Avoidance/visuels activÃ©s,
profiling dÃ©sactivÃ©. Seuils, workloads historiques et comparateurs inchangÃ©s.

```sh
build/visual-venv/bin/python tools/test/run_native_regression.py \
  --policy tools/test/regression/profiles/native-all.json \
  --reference-build build/stream001-projection-reference-build \
  --candidate-build build/Linux/native-performance \
  --output /tmp/stream001-estimate-verified --jobs 2
# Copier les rapports terminÃ©s vers le workspace dans la mÃªme session WSL.
```

Le [corpus externe](corpus-audit.json) conserve 1 536 comparaisons, zÃ©ro trajet
perdu, rÃ©sultat mal formÃ©, origine hors support ou erreur de requÃªte. Les six
succÃ¨s supplÃ©mentaires et 49 diffÃ©rences de nombre d'actions restent Ã  examiner.
Ce rejeu porte sur le code final, aprÃ¨s correction du coÃ»t ponctuel ; les
tests fonctionnels de la campagne couvrent aussi le corpus enregistrÃ©.
Le fichier historique `.btscase` reste absent. Ce lot ne clÃ´t ni STREAM-001 ni
REG-002 et ne constitue pas une certification physique gÃ©nÃ©rale.
