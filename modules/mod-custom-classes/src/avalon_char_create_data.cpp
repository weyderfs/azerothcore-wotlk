// Dados das classes e archetypes Avalon.
// Fonte de verdade: catalogo em `avalon_classes.py` + DBCs gerados.
// Este arquivo é compilado no módulo; para alterar, edite o gerador.

#include "avalon_char_create.h"

namespace
{
    // Classes 12-32 (21 classes). powerType: 0=Mana, 1=Rage, 3=Energy, 6=RunicPower
    // archetypeMask: bits dos archetypes disponíveis (ver g_avalonArchetypes)
    AvalonClassInfo const g_avalonClasses[] = {
        {12, "Barbarian",       1, 0x0001}, // Rage, archetype 0
        {13, "Bloodmage",       1, 0x0003}, // Rage, archetype 0+1
        {14, "Voidweaver",      0, 0x0004}, // Mana, archetype 2
        {15, "Stormcaller",     0, 0x0004}, // Mana, archetype 2
        {16, "Ironwarden",      1, 0x0001}, // Rage, archetype 0
        {17, "Soulforge",       3, 0x0008}, // Energy, archetype 3
        {18, "Ashen Knight",    1, 0x0001}, // Rage, archetype 0
        {19, "Dawnbringer",     0, 0x0010}, // Mana, archetype 4
        {20, "Nightstalker",    3, 0x0008}, // Energy, archetype 3
        {21, "Runemaster",      6, 0x0020}, // RunicPower, archetype 5
        {22, "Frostweaver",     0, 0x0004}, // Mana, archetype 2
        {23, "Flamewarden",     0, 0x0010}, // Mana, archetype 4
        {24, "Earthshaper",     1, 0x0001}, // Rage, archetype 0
        {25, "Windwalker",      3, 0x0008}, // Energy, archetype 3
        {26, "Spiritbinder",    0, 0x0040}, // Mana, archetype 6
        {27, "Venomblade",      3, 0x0008}, // Energy, archetype 3
        {28, "Lightwarden",     0, 0x0010}, // Mana, archetype 4
        {29, "Shadowdancer",    3, 0x0008}, // Energy, archetype 3
        {30, "Chronomancer",    0, 0x0080}, // Mana, archetype 7
        {31, "Gravitron",       1, 0x0001}, // Rage, archetype 0
        {32, "Aetherius",       0, 0x0100}, // Mana, archetype 8
    };

    size_t const g_avalonClassCount = sizeof(g_avalonClasses) / sizeof(g_avalonClasses[0]);

    // Archetypes (cada classe pode ter múltiplos via mask)
    AvalonArchetypeInfo const g_avalonArchetypes[] = {
        {0, 0x00000FFF, "Warlord",      "Mestre de armas e táticas de batalha"},
        {1, 0x00000002, "Sanguine",     "Manipula sangue e vitalidade"},
        {2, 0x0000001C, "Elementalist", "Domina os elementos brutos"},
        {3, 0x00000900, "Assassin",     "Golpes precisos e venenos"},
        {4, 0x00012000, "Paladin",      "Luz, escudo e retidão"},
        {5, 0x00000100, "Death Knight", "Runas, frio e morte"},
        {6, 0x00020000, "Shaman",       "Espíritos e totens ancestrais"},
        {7, 0x00400000, "Chronomancer", "Tempo, destino e paradoxos"},
        {8, 0x01000000, "Arcanist",     "Magia pura, mana infinita"},
    };

    size_t const g_avalonArchetypeCount = sizeof(g_avalonArchetypes) / sizeof(g_avalonArchetypes[0]);
} // namespace