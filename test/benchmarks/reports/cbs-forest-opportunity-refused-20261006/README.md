# Forêts retenues CBS : déclenchement payé refusé

PLAN-001 / ARCH-001, 6 octobre 2026, référence `de36b7c9`.

**Le déclenchement supplémentaire reste exclu de la production.** Il renforce des bornes mais ajoute 88 559 contrôles sur le catalogue à 12 aller ; le garde de ressources inchangé le refuse. Bibliothèque et headless de production sont identiques à la référence : aucun remplacement, budget relevé, mode public, ABI ou algorithme Java ajouté. Les 1 485 entrées natives suivies ont été comparées entre main et la copie Linux. Le HEAD de métadonnées détaché `2c63cb3b` reste conservé ; les contenus exacts sont qualifiés séparément.

## Cinq catégories bornées

1. **Topologie indépendante.** 1 024 graphes simples à cinq sommets, oracle de fermeture transitive, nombre d’arêtes et degré maximal : les arbres contenant une arête entre deux sommets non feuilles sont distingués des étoiles. Quatre refus structurels, vide sans lecture et chemin à 64 sommets. Clang 22, GCC 13, ASan/UBSan passent. Aucun coût n’est déduit de cette classification.

2. **Ownership et substitutions.** Deux formats réels de slots 56/64, source non copiable empruntée, identité temporelle périmée, snapshots des mots exacts, six observations payées et pool 2 048 inchangés, stockage libéré. Le port de capture const/noexcept inchangé est rejoué dans cette composition : copies aux limites 0/64, trois refus, saturation et propriétaires indépendants ; trois compilations identiques, dont sanitizers. Le tampon query-local de 1 024 captures est préalloué hors PMR avant le verrou ; copie sans allocation/I/O/sonde et présentation après destruction du verrou/scratch. Sa mémoire hors PMR ne qualifie pas la mémoire totale.

3. **Certificats pondérés indépendants.** 586 forêts pondérées finies : matching exhaustif et couverture entière exhaustive coïncident. Le chemin de poids 2/3/2 montre une perte gloutonne d’une unité ; témoins primal et dual exacts vérifiés après 24 renommages et quatre échelles, soit 96 variantes. Cette possibilité mathématique ne prouve pas un bénéfice de toute forêt d’identités.

4. **Architecture et lint.** Composition privée nommée sous le contrat d’éligibilité existant ; opportunité actuelle primaire. Collecteur courant et validation de graphe partagés, classification sans coût dans son fichier framework, capture sous port emprunté et propriétaire query-local séparé de la présentation. Deux unités strictes passent. Trois includes directs manquants ont d’abord été refusés ; sources/logs initiaux conservés, réparation et headless byte-identique vérifiés. Les probes denses, accès cache payés, maximum des bornes complètes, certification dyadique et capacités demeurent inchangés.

5. **Studio et analyse des coûts payés.** Cinq replays natifs : catalogues 12/24 dans les deux sens et 24 aller transformé. Deux cas à 12 arrivent ; trois cas à 24 restent au million. Les cinq diagnostics terminent sans refus/troncature de capture. Un des cinq gardes de ressources refuse l’activation : le diagnostic continue son périmètre fixe pour conserver les autres observations, sans convertir le refus en réussite du comportement. 705 graphes payés, 409 certificats plus forts que le pli original du même état, dont 237 avec une composante connue en arbre pertinent. Les propositions LP sont vérifiées en rationnels exacts sur les poids originaux ; permutation/cycles, contraintes, charges duales et témoins entiers vérifiés indépendamment. Les 705 optima de graphes connus sont certifiés et rejoignent le maximum publié. Inconnues = 0 ; aucun optimum de requête physique/global n’est annoncé.

| Replay | Captures | Renforce le pli courant | Dont arbre pertinent | Écart travail | Écart scratch PMR (octets) | Garde |
| --- | ---: | ---: | ---: | ---: | ---: | --- |
| 12 aller | 233 | 133 | 0 | +88559 | -24160 | REFUS |
| 12 retour | 0 | 0 | 0 | +0 | +0 | passe |
| 24 aller | 177 | 81 | 68 | +0 | -104248 | passe |
| 24 retour | 118 | 106 | 97 | +0 | -33656 | passe |
| 24 aller transformé | 177 | 89 | 72 | +0 | -88440 | passe |

Les 409 renforcements comparent la borne au pli original **du même état privé** ; ils ne sont pas 409 améliorations de requêtes contre main. La trajectoire de recherche privée change. Les arbres de provenance peuvent devenir des graphes pondérés différents après les probes payés ; aucun lien causal plus fin n’est supposé sans une observation explicite.

![Écarts natifs du déclenchement privé](resources.png)

Vert : baisse ou égalité ; rouge : hausse interdite. Axes communs par métrique, mêmes scènes et quotas. Les compteurs saturés des 24 ne prouvent aucun gain de travail. Aucun comparatif temporel ou vitesse CPU, total mémoire, replay Recast/Java/global nouveau n’est revendiqué pour ce diagnostic exclu ; le lot intégré précédent garde ses preuves propres.

Prochaine action : capturer et réutiliser les certificats complets déjà payés pendant le pli courant, sous port explicite et ownership du snapshot ; décliner les valeurs partielles, normalisations et identités périmées. Vérifier les préfixes d’annulation/budget, la complétude dyadique et le maximum avant de réexaminer une activation générique. Ne pas éviter ce refus par un nom, un nombre d’agents ou un quota augmenté. Les onze tickets et huit refus Studio à 24 restent ouverts. Aucun dossier propriétaire vidé.

Les sources, commandes, scènes, sorties natives, témoins, refus initiaux, réparations et producteurs sont dans `evidence.zip` ; `manifest.json` contrôle chaque entrée par SHA-256 et le CRC de l’archive a été vérifié.
