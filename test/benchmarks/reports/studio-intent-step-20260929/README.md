# Frames Studio différées — 29 septembre 2026

Base `0aef8925`, Windows ARM64 Release, ABI 1.120 inchangé.

Studio consomme `IPhysicalAvoidanceStep` pour les prévisions froides en cours de
simulation. Le headless utilise les mêmes phases sur son propriétaire. Le worker
emprunte un travail natif possédé par `RunnerIntentStep` ; sa destruction annule
et joint avant libération. `FramePublication` garde les métadonnées terminales
visibles jusqu'à la reprise, sans copier les contrôleurs, actions ou modèles.
L'horloge et la timeline publient une seule frame, sans rattrapage du temps mural.

Validation conservée dans `validation.tar.xz`, empreintes dans `manifest.json` :

- Portée persistante `editor-intents` : **6/6**, compilation incluse **80,23 s**.
  Huit replays de patrouille Ground/essaim Volume, originaux/édités et aller/retour :
  états position/vitesse/accélération, arrivées, cycles, attente, statut et traces
  exactement identiques à chaque frame synchrone/différée. **50** prévisions froides
  ultérieures suspendent la publication. Chaque reprise avance d'un seul pas.
- Reset, modification de révision, annulation explicite, reconstruction et
  destruction pendant une prévision ; reprise après Reset sans drapeau annulé.
- Voisins : **4/4** (actions réservées, continuation, modèles et parcours urbains),
  **22,63 s** compilation GUI incluse. Premier contrôle Studio **5/5**, 46,44 s.
- **10 unités clang-tidy** passent après correction des includes directs. Les
  diagnostics initiaux sont conservés. **0 clone** JSCPD dans les cinq unités
  d'orchestration ciblées, 681 lignes, seuils du dépôt inchangés. Cela ne certifie
  pas l'absence de duplication dans tout le projet.
- Six tests Python du runner de développement passent ; racine VCS IDE unique.
  Ces deux derniers contrôles figurent dans le journal de session.

Mesures de latence propriétaire du replay final (maxima observés, pas un SLA) :

| Domaine | Appel initial, y compris chemins rapides | Poll encore en attente | Fin de prévision |
| --- | ---: | ---: | ---: |
| Ground | 1,750 ms | 0,011 ms | 0,123 ms |
| Volume | 6,218 ms | 0,223 ms | 0,736 ms |

Le temps d'attente cumulé par replay reste de 0,15–0,19 s au sol et 5,40–6,94 s
en vol. Il inclut l'ordonnancement des polls, pas uniquement le CPU de prévision.
La capture et le certificat final restent sur le propriétaire ; un callback hôte
bloquant peut retarder l'annulation. Le premier replay, conservé, a aussi observé
un appel initial de 13,415 ms. Aucun gain de calcul natif ni verdict de benchmark
global n'est revendiqué ; les seuils natifs ne sont pas modifiés.

Les vues `catalog.png` et individuelles proviennent des rapports natifs édités,
sens inverse, via `tools/visualization/render_editor_campaign.py`. Images inspectées.
Les modèles, actions et réservations gardent leur composition réactive explicitement
rapportée ; ce lot ne leur invente pas de prévision continue. Grandes foules, coût
des prévisions et autres critères PLAN-001 restent ouverts. Aucun nouveau résultat
Linux, macOS ou GPU n'est annoncé.
