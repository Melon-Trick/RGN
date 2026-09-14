# REG-002 — Chronomètre interne et horloges WSL, 14 septembre 2026

Le calibrateur sait sélectionner un benchmark du manifeste, son chronomètre en
millisecondes et un plafond explicite. Il conserve le parcours complet par défaut.
Le plafond s'applique à chaque observation, chauffe comprise ; un dépassement
interne ne disparaît pas lorsque les médianes du processus restent stables.
La télémétrie CPU Linux est optionnelle et n'influence jamais le verdict.

## Résultats natifs

Une campagne fixée à **26 exécutions du benchmark historique inchangé** reproduit
un dépassement à **328,227 ms pour 320 ms**. Les médianes internes des trois rôles
sont 279,393 / 277,238 / 283,994 ms. Les contrôles relatifs passent, mais le plafond
absolu refuse la calibration. Le binaire garde le SHA-256
`96b9e15bdcdbf79eb6fdc5507c03408318e21764e97eda5340a9b788abba2759` des lots précédents.
[Toutes les observations](calibration.json.gz).

![Chauffes, contrôles et dépassement conservé](timing.png)

Les compteurs CPU du processus couvrent également la construction parallèle du
maillage. Ils ne permettent pas d'attribuer un retard à la phase de requête :
sur les 24 mesures après chauffe, médiane processus 384,569 ms écoulées et
535,252 ms CPU cumulées. Le passage à 328,227 ms de requêtes utilise 585,393 ms
CPU pour le processus complet, dont le temps écoulé est 441,458 ms.

Une **seconde expérience distincte de 26 exécutions** ajoute quatre lectures
d'horloges CPU autour de la boucle originale de 32 recherches. La géométrie,
les paramètres, le nombre de recherches et les contrôles restent inchangés ;
le benchmark source n'est pas édité. Les métriques fonctionnelles des 26 sorties
restent égales à celles du binaire original. La sonde est instrumentée et ses
temps ne remplacent jamais ceux du benchmark historique.

Cette sonde est également refusée (330,390 et 403,966 ms). Elle révèle surtout
une divergence d'horloges : le thread des requêtes annonce **440,673 ms CPU pour
403,966 ms écoulées**. Calculer une durée d'attente par soustraction serait donc
invalide ici. [Rapport](phase.json.gz) · [Source générée](phase_probe.cpp.gz) ·
[Rejeu de la sonde](phase_probe.py).

## Vérification indépendante avec OpenSSL et Windows

OpenSSL 3.0.13, SHA-256 sur blocs de 16 384 octets, sans `-multi` ni `-async_jobs` :
deux exécutions fixées à trois secondes donnent environ **3 274–3 276 ms CPU
pour 3 004 ms écoulées** sous Linux. Le programme et les empreintes sont conservés
dans le [rapport externe](openssl.json.gz), avec les journaux
[temps écoulé](openssl-elapsed.log.gz) et [temps CPU](openssl-cpu.log.gz).

Une observation supplémentaire borne l'exécution par deux marqueurs lus par
`Stopwatch` sous Windows, pour exclure le démarrage de WSL :

| Travail | Écoulé Linux | CPU Linux | Écoulé Windows |
| --- | ---: | ---: | ---: |
| OpenSSL SHA-256, 3 s demandées | 3 004,400 ms | 3 271,441 ms | 3 274,294 ms |
| Attente de 3 s, sans calcul | 3 013,001 ms | 13,745 ms | 3 284,782 ms |

La durée Windows dépasse la durée Linux d'environ **9 % dans les deux cas**.
Ces mesures incluent l'incertitude de livraison des marqueurs dans le pipe.
Elles établissent une divergence observable hors du moteur ; elles n'identifient
pas sa cause précise dans WSL/Hyper-V et ne prouvent pas qu'elle explique les pics
intermittents du streaming. Source d'horloge active : `hyperv_clocksource_tsc_page`,
WSL 2.6.3.0, noyau ARM64 6.6.87.2. Aucune horloge système n'a été modifiée.
[OpenSSL/Windows](host-clock.json) · [Attente/Windows](host-sleep.json).

**Aucun facteur de correction de 9 % n'est appliqué. Aucun plafond n'est changé.**
La calibration et la campagne globale restent refusées, et REG-002 reste ouverte.
La prochaine validation temporelle doit établir une horloge de référence fiable
avant d'interpréter les écarts CPU/temps écoulé ou de comparer des plateformes.
Les six routes supplémentaires et 49 écarts d'actions du corpus restent un travail
fonctionnel indépendant, qui peut avancer sans transformer ces refus en succès.

## Validation et rejeu

**42 tests passent sous Windows et WSL**, avec les anciens contrats CMake et
mutations. Les nouveaux cas couvrent plafond interne, pic pendant la chauffe,
compteur manquant/non fini, sélection invalide, inventaire complet par défaut
et conservation d'un échec de processus pendant la collecte CPU.
[Échecs du nouveau contrat avant implémentation](red.log.gz) ·
[Windows](windows-tests.log.gz) · [WSL](wsl-tests.log.gz) · [Empreintes et environnement](validation.json).
Le renderer partagé affiche aussi les calibrations ; le rendu de l'ancien
catalogue reste identique octet pour octet et la nouvelle image a été inspectée.

```sh
python3 tools/test/calibrate_native_regression.py \
  --build build/Linux/native-performance --benchmark ground-streaming \
  --metric-ms query_total_ms --ceiling-ms 320 --process-resources \
  --output /tmp/streaming-diagnostic --jobs 2
python3 test/benchmarks/reports/stream-diagnostic-20260914/phase_probe.py \
  --build build/Linux/native-performance \
  --baseline-report test/benchmarks/reports/stream-diagnostic-20260914/calibration.json.gz \
  --output /tmp/query-cpu
python3 test/benchmarks/reports/stream-diagnostic-20260914/openssl_probe.py --output /tmp/openssl-clock
```

Copier les sorties terminées vers le workspace dans la même session WSL. Depuis
PowerShell, `host_clock.ps1 -OutputPath <fichier.json>` observe OpenSSL ; ajouter
`-Mode sleep` observe l'attente. Les scripts résident dans ce dossier de preuve.
