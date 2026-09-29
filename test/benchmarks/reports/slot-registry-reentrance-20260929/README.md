# Retrait des propriétaires des registres — ARCH-001

La primitive `SlotRegistry` partage maintenant la libération hors verrou pour
erase, replace, clear, rollback de batch et échec d'admission. Clear publie tous
les retraits avant les callbacks ; les nouvelles entrées inscrites par ces
callbacks survivent à l'opération extérieure. Les générations restent conservées.

Un scratch de retrait est admis et facturé à l'insertion. Clear et rollback
n'allouent pas pour leur nettoyage ; les désallocations PMR du stockage restent
sérialisées par le verrou d'écriture. Cette réserve augmente réellement le
stockage admis du registre : elle n'est pas exclue du quota pour masquer son coût.

Les cinq anciens blocages sont reproduits dans des exécutables isolés puis
arrêtés après deux secondes. Les cinq corrections passent, ainsi que trois
contrats historiques Engine d'admission, publication, générations et nettoyage
sous refus d'allocation. [Avant/après](before-after.json), [validation](validation.json).

La préparation d'un batch actif conserve son contrat de callbacks **en lecture
seule**, y compris pour un argument rejeté. Les écritures réentrantes sont garanties
à la libération après publication/rollback, pas pendant la préparation des handles
provisoires. Détruire/déplacer le registre depuis son callback reste interdit.
Ce lot ne clôture pas l'audit de tous les verrous externes des consommateurs.
