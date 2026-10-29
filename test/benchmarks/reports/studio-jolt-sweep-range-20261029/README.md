# Garde des carrés de balayage Jolt — KIN-001

Les normes partagées devenues robustes conservent une longueur finie pour des
vecteurs dont le carré binary32 déborde. Le garde Studio déduisait implicitement
la représentabilité des intermédiaires Jolt de cette seule longueur : le test
historique retrouve un balayage invalide retourné sans contact.

La frontière `BodyAudit::collide` vérifie maintenant explicitement la finitude
du carré de déplacement, avant tout appel de collision Jolt. Les normes Native
restent robustes ; aucun seuil, défaut, budget ou attendu n’est modifié. Ce garde
ne constitue pas une qualification de tous les intermédiaires numériques Jolt.

Rejeu Windows de l’objet `BodyAudit` du parent, injecté avant l’archive Studio
dans le lien du test existant : compilation/lien passent, test retourne1.
Le même objet avec la seule condition de finitude supplémentaire retourne0.
Cette reproduction isole la garde du refactor de registration Jolt en cours.

Le test conserve48 géométries,96 paires relatives, trois modes invalides,
12 contacts compacts,108 refus d’ancres,12 refus de centres et84 refus de
balayages. Les nouvelles données ne remplacent aucune assertion historique.
Qualification ciblée Windows de cet adaptateur ; aucun passage global, Java,
physique Lab ou comportement de navigation n’est déduit de ce rejeu.

`evidence.tar.xz` conserve sources originales/corrigées, commandes de compilation
et de lien, codes retour et sorties. Les exécutables privés reconstructibles
sont identifiés dans le reçu, sans doublonner le SDK.
