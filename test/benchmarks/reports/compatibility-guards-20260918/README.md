# Gardes de compatibilité — 18 septembre 2026

La campagne Windows du lot runner révélait deux échecs de garde, conservés
dans son [bilan](../runner-dynamics-20260918/README.md).

- Le layout historique ABI 1.7 attend 24 octets pour le scheduler. Le champ
  `events` ajouté en 1.46 porte la structure actuelle à 32 octets, mais le
  préfixe de 24 octets reste accepté. L'outil émet désormais la taille du préfixe
  pour `--abi-1.7`, sans modifier le fichier de référence historique.
- Douze valeurs par défaut archives/streaming ont migré vers le schéma généré.
  L'inventaire des littéraux détenus retire ces entrées devenues absentes ; leurs
  valeurs restent inchangées et vérifiées par le contrôle du générateur.

Rejeu : `ctest --test-dir build/Windows/native-dev -R
'config-generation|numeric-default-baseline|c-api-v1-7-layout' --output-on-failure`.
Les trois contrôles passent. L'[archive](evidence.zip) contient le résultat
initial du layout et le journal/JUnit du rejeu. Aucun seuil n'est assoupli.
