# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T20c : retirer un permis sans perdre la protection en cours

### Contexte et exigences

U02, U03, U07 et U19 demandent une coordination compatible avec les
mouvements physiques déclarés et l'état observé. Le
[permis D61](docs/kernel.md#coordination-permits) lie l'admission et le
reçu. [D62](docs/kernel.md#coordination-contingency) protège une
dépendance jusqu'à sa frontière et [D99](docs/kernel.md#coordination-group-braking)
vérifie le remplacement atomique de branches à une frontière commune.
Une révocation de politique doit fermer les nouveaux départs. Une
application déjà possible peut encore devoir être réconciliée et sa
protection physique doit rester active jusqu'à une frontière prouvée.

### Travail et critères de fin

1. Tracer l'offre, l'effet, le reçu et la libération dans
   `MovementPhasePermit`, `MovementExecution` et l'hôte de forces.
   Identifier le propriétaire de la révocation et les états où la
   phase peut encore avoir produit un effet.
2. Raccorder le retrait explicite au propriétaire existant. Refuser un
   permis retiré avant effet. Si l'effet est possible ou confirmé,
   conserver les protections et la réconciliation jusqu'à une
   frontière observée. Distinguer un retrait de politique d'une
   géométrie devenue incompatible avec la preuve physique.
3. Qualifier trois à cinq catégories ciblées, avant effet, en phase
   engagée, avec reçu inconnu et avec révision ou quota insuffisant.
   Vérifier le trajet observé, la libération des protections et la
   mémoire sur Windows, Linux et ASan/UBSan.

### Sources à confronter

- Les contraintes temporelles explicites distinguent les événements et
  la marge dont ils disposent. [Hönig et al.](https://whoenig.github.io/publications/2016_ICAPS_Hoenig.pdf).
- La trajectoire engagée conserve un rôle distinct de la proposition
  suivante en présence de délais. [Kondo et al.](https://arxiv.org/abs/2303.06222).
- Un résultat de transport inconnu ne permet pas de conclure sur
  l'effet. [RFC 5531 §5](https://www.rfc-editor.org/rfc/rfc5531.html#section-5).

### Prochaine action

Auditer la garde d'admission de l'hôte et sa protection après effet.
Reproduire une révocation entre proposition et envoi et une révocation
pendant la réconciliation. Déterminer si le propriétaire actuel suffit
à l'exprimer avec les identités existantes.
