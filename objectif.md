# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T28a — Rejoindre le guide depuis une pose déviée

### Contexte et exigences

Le cahier des charges demande de choisir entre continuer, réparer,
replanifier, attendre ou refuser quand le corps observé dévie.
Le [suivi natif](docs/kernel.md#owner-following) adapte ses phases
depuis des observations admises. L'[exécution](docs/kernel.md#observed-execution)
interrompt sur un écart hors contrat et la [session à départ mobile](docs/kernel.md#mobile-navigation)
sait réparer depuis un départ résolu. Le raccord explicite
`RESUME_PATH` reste différé. L'utilisateur a demandé ce qui
arrive après une petite ou une grande déviation, y compris sur
une route longue. Qualifier d'abord la reprise locale Ground et
Volume avec les propriétaires existants.

### P01 — Décider depuis la faisabilité et la progression observée

Sur une frontière d'exécution où la modification est autorisée,
examiner un nombre borné de points en aval dans le guide résident.
Préparer la jonction depuis l'état complet observé avec le corps,
les modèles du profil et le monde courant. Vérifier le volume
balayé, la continuité d'état, les transitions obligatoires et le
suffixe qui sera conservé. Publier seulement une jonction admise
sous la même autorité et son grant. Un point proche qui se trouve
derrière un mur ou de l'autre côté d'un changement d'appui peut
être irréalisable. Une distance mondiale seule ne classe donc
pas l'écart.

Si le raccord manque de couverture ou de preuve, conserver le
mouvement déjà autorisé tant que sa branche sûre reste valide.
Sinon appliquer le repli physique de l'hôte. La session pourra
replanifier depuis la pose confirmée à la libération, avec ses
limites et son solveur existants. Une commande en vol ou de
résultat inconnu conserve la propriété jusqu'à résolution.
Éviter le repositionnement, le retour forcé au dernier waypoint
et la reconstruction du guide mondial à chaque écart.
[Detour, limites des corrections locales](https://recastnav.com/classdtPathCorridor.html) ·
[Coulter, suivi et visée en avant](https://publications.ri.cmu.edu/implementation-of-the-pure-pursuit-path-tracking-algorithm) ·
[Koenig et Likhachev, réparation depuis un départ mobile](https://cdn.aaai.org/AAAI/2002/AAAI02-072.pdf) ·
[OMPL, validité de mouvement](https://ompl.kavrakilab.org/stateValidation.html)

### Critères de fin

1. Qualifier en Ground et Volume un raccord depuis un écart
   latéral qui conserve la progression et l'identité d'exécution.
2. Refuser le raccord au travers d'un obstacle ou qui saute une
   transition obligatoire. Observer le repli ou le statut de
   replanification depuis l'état physique.
3. Vérifier les révisions périmées, les quotas et les reçus inconnus
   sans publier de nouvelle commande sur l'autorité engagée.
4. Exercer un guide lissé ou régional sans conserver davantage
   que la fenêtre de reprise configurée. Mesurer les coûts et
   documenter les cas restant au-delà de cette tranche.

### Prochaine action

Auditer le curseur et les politiques déjà partagés par le suivi
Ground et Volume. Identifier la frontière où la préparation peut
lier un raccord à l'état observé sans remplacer la phase engagée.
Établir les tests de franchissement et de refus sur cette frontière.
