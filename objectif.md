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

### P01 — Une inscription par permis chez son propriétaire

Le suivi D61 prépare et transporte l'identité du permis. L'hôte
vérifie ses pairs immédiatement avant effet et conserve le reçu.
Le propriétaire de l'inscription doit distinguer l'offre de la
protection effectivement engagée. Une demande de retrait ferme une
offre. Si la phase est engagée, elle interdit le renouvellement de
l'inscription et conserve la protection jusqu'à la frontière observée.
Le retrait porte sur l'identité exacte. Le propriétaire garde la
dernière révision pour empêcher la réémission d'un permis retiré.

L'inscription tient dans un objet fixe sans collection. Le
propriétaire des permis peut composer plusieurs inscriptions sous son
quota. Il garde les preuves des pairs, le contrôle physique et le
protocole de reçus existant. Le passage à l'état engagé est la dernière
garde avant effet, dans la transaction de l'hôte. La libération exige
une observation postérieure de l'exécution liée, à l'échéance déclarée,
dans la source attendue et à l'état terminal sous tolérances explicites.
Un reçu de transport inconnu se règle par
le même destinataire, sans rejouer la commande. Si la géométrie change,
la preuve physique peut devenir périmée indépendamment du retrait.

Effacer l'inscription à la première demande de retrait libérerait
une dépendance potentiellement encore engagée. Retenir une table de
tous les permis augmenterait l'état sans améliorer la preuve de
l'effet courant. Une garde locale à l'inscription conserve les
identités de la transaction et le coût constant. Les sources
ci-dessus distinguent événements d'exécution, trajectoires engagées
et résolution d'un résultat de transport incertain.

### Validation de P01 et clôture

[D100](docs/kernel.md#coordination-permit-revocation) qualifie les
cinq catégories sur l'hôte synchronisé. L'inscription tient dans
104 octets sur les deux OS. Le retrait ferme une offre, conserve
la protection engagée, et laisse le destinataire régler le reçu
original. Le quota et la révision physique refusent les effets
non prouvés. Les 19 tests natifs, deux tests Studio et le SDK
installé passent sur Windows et Linux. Sept catégories passent sous
ASan/UBSan.

T20c est qualifiée pour une inscription et sa dépendance observée.
Les interactions de plusieurs inscriptions, les branches mixtes et
les autres hôtes restent au backlog.
