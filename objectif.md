# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T116 — Renouveler le permis d'une jonction régionale en C et Java

### Contexte et exigences

Les [bindings régionaux](docs/build.md#java-regional-continuation) transfèrent
des fenêtres sous la même autorité, avec [Ground et Volume](docs/build.md#java-regional-geometry).
Après un écart à la frontière, le [noyau](docs/kernel.md#regional-frontier-recovery)
peut déjà préparer un raccord depuis l'état réellement observé et garder le
suffixe. Il demande un permis neuf que le binding ne sait pas encore transmettre
à la proposition. U04, U07 et U08 exigent une reprise physique sous les limites
de l'autorité et du parcours distant.

### P01 — Renouveler à partir de l'observation qualifiée

Raccorder la proposition régionale du noyau à l'API d'exécution existante.
L'hôte doit pouvoir identifier la frontière et soumettre l'observation et le
nouveau permis sous le grant courant. La transition transporte ce permis
jusqu'au reçu. Le raccord conserve les fenêtres, la destination et l'identité
d'exécution. Le noyau décide si l'écart peut être raccordé sous le modèle et
les limites courantes. Pour un écart hors de cette enveloppe ou un permis
révoqué, observer le règlement de l'interruption avant la suite.

Projeter la pose sur l'ancre masquerait l'écart physique. Relancer le guide à
chaque écart ferait perdre le suffixe déjà disponible. La reprise par un autre
guide après un arrêt observé reste une opération distincte.
[Detour, suivi et ajustement de corridor](https://recastnav.com/classdtPathCorridor.html) ·
[Fraichard et Asama, sûreté du mouvement](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Birrell et Nelson, identification des effets et reçus](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf).

### P02 — Exposer le signal et la proposition sans modifier l'ABI existante

Une lecture séparée rapporte le permis de la frontière active et l'écart
déjà observé. La même garde native détermine si la proposition de
continuation peut être évaluée. L'état peut avoir changé depuis le reçu,
donc le noyau vérifie à nouveau l'observation fournie. La commande et le
reçu gardent leur format de l'ABI 3. Aucun budget supplémentaire et aucune
nouvelle autorité ne sont créés. Une proposition en attente conserve son
identité jusqu'au règlement. Voir les trois sources de P01.

### Critères de fin

1. C et Java peuvent proposer une continuation avec une observation et un
   permis renouvelé sous le même propriétaire et le même grant.
2. Un écart raccordable en Ground et Volume conserve le suffixe et mène
   au reçu final. Un reçu à l'ancien permis reste en attente puis le bon
   reçu règle le même effet.
3. Les écarts hors enveloppe, les observations périmées et les refus de
   permission gardent des issues explicites. Vérifier la frontière avec
   l'interruption et le reçu d'arrêt.
4. Rejouer les contrats directs C et Java et les bancs natifs ciblés.
   Documenter ce qui relève du raccord et ce qui relève du recalcul.

### Prochaine action

Les quatre critères sont vérifiés dans le
[contrat de renouvellement](docs/build.md#java-regional-renewal).
Commiter et passer au départ régional depuis l'arrêt observé.
