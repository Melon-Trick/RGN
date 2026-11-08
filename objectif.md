# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T114 — Enchaîner des fenêtres régionales dans les bindings C et Java

### Contexte et exigences

U07 et U08 demandent un parcours distant sous plafond de mémoire. Le
[binding T113](docs/build.md#java-regional-route) raffine un seul pas et
confirme son arrivée observée. Le [noyau natif](docs/kernel.md#native-regional-rolling)
sait déjà transférer la fenêtre suivante à l'autorité engagée. Il exige le
même propriétaire de monde, l'égalité de l'ancre et de l'état de jonction,
un permis explicite et un plafond commun. Les plans du binding possèdent
aujourd'hui chacun leur propre adaptateur du monde.

### P01 — Raccorder le transfert natif et conserver le propriétaire du monde

Étudier un propriétaire de monde partagé entre le plan initial et le
plan successeur, avec une durée de vie indépendante de l'emprunt des
tableaux de région. Utiliser le transfert natif pour remettre la séquence
et la fenêtre au même mouvement engagé. Le reçu doit transporter le
permis de continuation vérifié par l'hôte, en plus de la révision de
fenêtre déjà raccordée. Préparer le successeur séparément borne la
charge et autorise son refus. Ouvrir une seconde exécution à chaque
jonction créerait deux épisodes d'autorité. Donner au guide abstrait le
pouvoir d'admettre le successeur contournerait le contrôle du corps.
La réparation du guide après arrêt et la coordination de groupe ont
leurs contrats natifs distincts.
[Botea et al., raffinement par régions](https://citeseerx.ist.psu.edu/document?doi=b0f0432ba69e4d730b93a75e3d19c8e9d811efac) ·
[Detour, corridor et passages explicites](https://recastnav.com/classdtPathCorridor.html) ·
[OpenJDK, durée de vie FFM](https://openjdk.org/jeps/454).

### P02 — Rendre le monde régional partageable et observable

Un handle régional possède le validateur et sa révision. Les plans issus
de ce handle partagent l'adaptateur natif, et sa fermeture est refusée
tant qu'un plan l'utilise. Java ferme l'arène du callback après le succès
de cette fermeture. Le raffinage indépendant reste disponible pour un
seul pas. Le transfert réutilise le noyau, qui contrôle l'identité réelle
du monde et les deux fenêtres sous le plafond donné. Le handle du plan
successeur reste destructible après transfert. Le propriétaire rapporte
la résidence des fenêtres pour préparer le prochain chargement sous
la marge disponible. L'ABI transporte le permis, avec la révision de
fenêtre déjà exigée. Voir les trois sources de P01.

### Critères de fin

1. C et Java peuvent préparer et transférer la prochaine fenêtre depuis
   le même monde, avec un permis de continuation et un plafond partagé.
   Le transfert consomme le plan successeur seulement après succès.
2. La commande transporte la révision et le permis à vérifier. Un reçu
   erroné reste en attente. Le reçu valide change la fenêtre et conserve
   le même propriétaire de mouvement.
3. Un trajet avec plusieurs transferts vérifie l'identité de l'autorité,
   la libération du détail précédent, la borne de mémoire et le reçu final.
   Vérifier aussi le refus sous quota et une jonction incompatible.
4. Rejouer les contrats directs C et Java, le banc natif du transfert et
   documenter la frontière de propriété et les limites.

### Prochaine action

Les quatre critères sont qualifiés dans le
[contrat de transfert](docs/build.md#java-regional-continuation).
Commiter et passer au chargement du détail depuis les providers natifs.
