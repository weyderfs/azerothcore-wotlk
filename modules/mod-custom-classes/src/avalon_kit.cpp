// Comandos de diagnostico do kit Avalon (`.avalon probe|cast|set|spawn|despawn`).
//
// Os `.cast`/`.set` do core sao Console::No: o SOAP nao tem sessao de jogador e
// nao consegue usa-los. Estes resolvem o jogador por nome, entao a prova em jogo
// do kit (tools/kit_soap.py) roda por console. O probe imprime estado em linhas
// chave=valor — contrato lido pelo driver.

#include "Chat.h"
#include "Creature.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "TemporarySummon.h"

#include "avalon_kit.h"

#include <algorithm>
#include <string>

namespace
{
/// Teto do Rage no core (GetCreatePowers(POWER_RAGE) devolve 1000).
uint32 const RAGE_MAX = 1000;

float ShadowPower(Unit* unit)
{
    return unit->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW);
}

void PrintAuras(ChatHandler* handler, Unit* unit)
{
    for (auto const& entry : unit->GetOwnedAuras())
    {
        Aura* aura = entry.second;
        if (!aura)
            continue;

        AuraEffect* effect = aura->GetEffect(0);
        handler->PSendSysMessage("AvalonKit: aura={} stacks={} amount={}",
            aura->GetId(), uint32(aura->GetStackAmount()),
            effect ? int32(effect->GetAmount()) : int32(0));
    }
}

/// Remove todos os temp summons da entry em 30 yd e devolve quantos sairam.
/// Um `spawn` por cenario deixava summons antigos sobrepostos: o
/// `FindNearestCreature` passava a alternar entre instancias (HP e lifetime
/// diferentes) e o driver lia o alvo errado.
uint32 DespawnKitSummons(Player* player, uint32 entry)
{
    std::list<Creature*> creatures;
    player->GetCreatureListWithEntryInGrid(creatures, entry, 30.0f);

    uint32 removed = 0;
    for (Creature* creature : creatures)
    {
        if (!creature || !creature->IsInWorld() || !creature->IsSummon())
            continue;
        creature->DespawnOrUnsummon();
        ++removed;
    }
    return removed;
}

} // namespace

Player* AvalonResolvePlayer(ChatHandler* handler, std::string const& name)
{
    if (Player* self = handler->GetPlayer())
    {
        if (name.empty() || self->GetName() == name)
            return self;
    }
    return ObjectAccessor::FindPlayerByName(name);
}

bool HandleKitProbe(ChatHandler* handler, std::string const& playerName,
    Optional<uint32> targetEntry)
{
    Player* player = AvalonResolvePlayer(handler, playerName);
    if (!player)
    {
        handler->SendSysMessage("Avalon: jogador nao encontrado (precisa estar online).");
        return false;
    }

    handler->PSendSysMessage(
        "AvalonKit: player={} level={} hp={}/{} rage={}/{} mana={}/{} sp={} cast={}",
        player->GetName(), uint32(player->GetLevel()),
        player->GetHealth(), player->GetMaxHealth(),
        player->GetPower(POWER_RAGE), player->GetMaxPower(POWER_RAGE),
        player->GetPower(POWER_MANA), player->GetMaxPower(POWER_MANA),
        uint32(ShadowPower(player)),
        player->IsNonMeleeSpellCast(false) ? 1u : 0u);

    PrintAuras(handler, player);

    if (targetEntry && *targetEntry)
    {
        Creature* target = player->FindNearestCreature(*targetEntry, 30.0f);
        if (!target)
        {
            handler->PSendSysMessage("AvalonKit: criatura {} nao encontrada em 30 yd.",
                *targetEntry);
            return true;
        }

        handler->PSendSysMessage("AvalonKit: target={} entry={} hp={}/{}",
            target->GetName(), target->GetEntry(), target->GetHealth(),
            target->GetMaxHealth());
        PrintAuras(handler, target);
    }

    return true;
}

bool HandleKitCast(ChatHandler* handler, std::string const& playerName,
    uint32 spellId, Optional<uint32> creatureEntry)
{
    Player* player = AvalonResolvePlayer(handler, playerName);
    if (!player)
    {
        handler->SendSysMessage("Avalon: jogador nao encontrado (precisa estar online).");
        return false;
    }

    Unit* target = player;
    if (creatureEntry && *creatureEntry)
    {
        Creature* creature = player->FindNearestCreature(*creatureEntry, 30.0f);
        if (!creature)
        {
            handler->PSendSysMessage("AvalonKit: criatura {} nao encontrada em 30 yd.",
                *creatureEntry);
            return true;
        }
        target = creature;
    }

    SpellCastResult const result = player->CastSpell(target, spellId, false);
    // `SPELL_CAST_OK` e' 255 no core ("custom value, must not be sent to
    // client"); quem decide sucesso e' o servidor, nao o driver — por isso o
    // veredito vai explicito em `ok=`, ao lado do codigo cru.
    bool const ok = result == SPELL_CAST_OK || result == SPELL_FAILED_SUCCESS;
    handler->PSendSysMessage("AvalonKit: cast spell={} target={} result={} ok={}",
        spellId, target->GetName(), uint32(result), ok ? 1 : 0);
    // Devolver `false` aqui faria o ChatHandler imprimir o texto de USAGE em
    // cima do resultado — o veredito ja' vai em `ok=`.
    return true;
}

bool HandleKitSpawn(ChatHandler* handler, std::string const& playerName,
    uint32 entry, Optional<uint32> seconds)
{
    Player* player = AvalonResolvePlayer(handler, playerName);
    if (!player)
    {
        handler->SendSysMessage("Avalon: jogador nao encontrado (precisa estar online).");
        return false;
    }

    // Alvo de teste: temp summon na frente do jogador. Um por entry: os
    // anteriores sao removidos antes, senao o driver le instancias diferentes.
    uint32 const cleaned = DespawnKitSummons(player, entry);

    uint32 const lifetime = std::min<uint32>(seconds && *seconds ? *seconds : 900, 3600);
    float x, y, z;
    player->GetClosePoint(x, y, z, player->GetCombatReach(), 3.0f);
    TempSummon* summon = player->SummonCreature(entry, x, y, z,
        player->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, lifetime * 1000);
    if (!summon)
    {
        handler->PSendSysMessage("AvalonKit: falhou summonar entry={}.", entry);
        return true;
    }

    handler->PSendSysMessage("AvalonKit: spawn entry={} guid={} lifetime={}s cleaned={}",
        entry, summon->GetGUID().GetCounter(), lifetime, cleaned);
    return true;
}

bool HandleKitDespawn(ChatHandler* handler, std::string const& playerName, uint32 entry)
{
    Player* player = AvalonResolvePlayer(handler, playerName);
    if (!player)
    {
        handler->SendSysMessage("Avalon: jogador nao encontrado (precisa estar online).");
        return false;
    }

    // Remove todos os summons da entry; spawn estatico nao e' tocado.
    uint32 const removed = DespawnKitSummons(player, entry);
    if (!removed)
    {
        Creature* staticSpawn = player->FindNearestCreature(entry, 30.0f);
        handler->PSendSysMessage("AvalonKit: entry={} sem summon em 30 yd{}",
            entry, staticSpawn ? " (ha spawn estatico; nao removo)" : "");
        return true;
    }

    handler->PSendSysMessage("AvalonKit: despawn entry={} removidos={}", entry, removed);
    return true;
}

bool HandleKitSet(ChatHandler* handler, std::string const& playerName,
    uint32 hpPercent, uint32 ragePercent)
{
    Player* player = AvalonResolvePlayer(handler, playerName);
    if (!player)
    {
        handler->SendSysMessage("Avalon: jogador nao encontrado (precisa estar online).");
        return false;
    }

    uint32 const hp = std::max<uint32>(1,
        player->GetMaxHealth() * std::min<uint32>(hpPercent, 100) / 100);
    player->SetHealth(hp);
    player->SetPower(POWER_RAGE, RAGE_MAX * std::min<uint32>(ragePercent, 100) / 100);

    handler->PSendSysMessage("AvalonKit: set hp={}/{} rage={}/{}",
        player->GetHealth(), player->GetMaxHealth(),
        player->GetPower(POWER_RAGE), player->GetMaxPower(POWER_RAGE));
    return true;
}
