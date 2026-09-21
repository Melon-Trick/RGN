# Services de providers hôtes — 21 septembre 2026

ABI 1.66 : 384 fonctions et 27 familles de configuration contrôlées.
Inspection, oracle retenu et préférence de dégagement hôtes partagent les contrats
C++/C/Java. [Contrat](../../../../docs/host_provider_services.md).

| Validation | Résultat |
| --- | --- |
| Windows ARM64 Release complet | 171/171 |
| Windows minimal ciblé | 1/1 |
| Linux ARM64 ciblé | 3/3 |
| Java complet Windows/Linux et minimal Windows | passent |
| clang-tidy, sept unités modifiées | aucun diagnostic final |
| Spotless/Javadoc, layouts, parité, génération | passent |
| Défauts numériques | 63 candidats inchangés |

Régressions : anciens descripteurs de 40 octets, propriétaire partagé et dernière
libération, score natif par défaut et override hôte, disponibilité sans géométrie,
refus explicite, validation de métadonnées, Path complet, fermeture des handles
originaux, causes d'exceptions Java, reprise et fermeture réentrante refusée.
Probe : ancien header 1.65 refusé, nouveau accepté. Les diagnostics initiaux de
fixtures/includes, la correction du nom de cible Linux et l'ancien test de révision
sont conservés. Le défaut de dégagement est comparé au calcul natif existant.

AST : 1 222 fichiers, 7 151 méthodes, 138 fichiers avec erreurs de parsing ; aucun
groupe exact substantiel production/support, 45 groupes normalisés C++ et 60 Java.
PMD : 13 groupes C++ historiques exacts de production, zéro Java/support ; jscpd :
trois groupes d'importations Java, seuil zéro refusé. Le déplacement du codec
collision évite un second adaptateur. Ces scans ne prouvent pas zéro duplication.

Pas de modification des algorithmes ni de revendication de gain de performance.
La suite complète rejoue les corpus et campagnes historiques. Les refus globaux
Linux antérieurs, REG-002 et LINT-002 ne sont pas effacés. L'immuabilité, la validité
physique et l'admission du travail propre au host restent des obligations du host.

[evidence.zip](evidence.zip) : journaux, audits et manifestes SHA-256.
