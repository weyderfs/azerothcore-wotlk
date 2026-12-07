// Character creation protocol for Ashes of Avalon (21 classes).
//
// Fluxo:
// 1. Cliente entra no char select -> servidor envia AVALON_SMSG_PROBE (handshake)
// 2. Cliente abre UI de criação custom -> pede detalhes de classe
// 3. Servidor envia AVALON_SMSG_CHAR_CLASS_DETAILS (todas as 21 classes)
// 4. Cliente pede archetypes -> servidor envia AVALON_SMSG_CHAR_ARCHETYPES
// 5. Cliente seleciona classe + archetype -> AVALON_CMSG_CHAR_SELECT_CLASS
// 6. Cliente finaliza com nome/customização -> AVALON_CMSG_CHAR_CREATE_FINAL
// 7. Servidor cria personagem e responde sucesso/falha

#include "avalon_char_create.h"
#include "avalon_opcodes.h"
#include "Chat.h"
#include "DatabaseEnv.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "WorldPacket.h"
#include "WorldSession.h"

namespace
{
    // Catálogo de classes Avalon (ID 12-32). Fonte de verdade: DBC/DB.
    struct AvalonClassInfo
    {
        uint32 classId;
        char const* name;
        uint8_t powerType;      // 0=Mana, 1=Rage, 3=Energy, etc.
        uint32_t archetypeMask; // bits dos archetypes disponíveis
    };

    // Definido em avalon_char_create_data.cpp (gerado a partir do catalogo)
    extern AvalonClassInfo const g_avalonClasses[];
    extern size_t const g_avalonClassCount;

    // Archetypes disponíveis (fonte: DBC CharacterArchetypes)
    struct AvalonArchetypeInfo
    {
        uint32 archetypeId;
        uint32 classMask;       // classes que podem usar
        char const* name;
        char const* description;
    };

    extern AvalonArchetypeInfo const g_avalonArchetypes[];
    extern size_t const g_avalonArchetypeCount;

    void SendClassDetails(WorldSession* session)
    {
        WorldPacket data(AVALON_SMSG_CHAR_CLASS_DETAILS);
        data << uint32(g_avalonClassCount);
        for (size_t i = 0; i < g_avalonClassCount; ++i)
        {
            auto const& c = g_avalonClasses[i];
            data << c.classId;
            data << c.name;
            data << uint8(c.powerType);
            data << c.archetypeMask;
        }
        session->SendPacket(&data);
        LOG_INFO("module", "AvalonCharCreate: sent {} class details to account {}",
            g_avalonClassCount, session->GetAccountId());
    }

    void SendArchetypes(WorldSession* session)
    {
        WorldPacket data(AVALON_SMSG_CHAR_ARCHETYPES);
        data << uint32(g_avalonArchetypeCount);
        for (size_t i = 0; i < g_avalonArchetypeCount; ++i)
        {
            auto const& a = g_avalonArchetypes[i];
            data << a.archetypeId;
            data << a.classMask;
            data << a.name;
            data << a.description;
        }
        session->SendPacket(&data);
        LOG_INFO("module", "AvalonCharCreate: sent {} archetypes to account {}",
            g_avalonArchetypeCount, session->GetAccountId());
    }

    void HandleSelectClass(WorldSession* session, WorldPacket& packet)
    {
        uint32 classId = 0;
        uint32 archetypeId = 0;
        packet >> classId >> archetypeId;

        // Validar: classe existe no nosso catálogo?
        bool validClass = false;
        for (size_t i = 0; i < g_avalonClassCount; ++i)
        {
            if (g_avalonClasses[i].classId == classId)
            {
                validClass = true;
                // Verificar se archetype é compatível
                if ((g_avalonClasses[i].archetypeMask & (1u << archetypeId)) == 0)
                {
                    session->SendNotification("Archetype incompatível com a classe.");
                    return;
                }
                break;
            }
        }

        if (!validClass)
        {
            session->SendNotification("Classe inválida.");
            return;
        }

        // Armazenar seleção temporária na sessão
        session->SetSessionData("avalon_class", classId);
        session->SetSessionData("avalon_archetype", archetypeId);

        // Responder OK -> cliente avança para tela de nome/customização
        WorldPacket response(AVALON_SMSG_CHAR_CLASS_DETAILS); // reuso opcode como ACK
        response << uint32(1);
        response << classId;
        response << ""; // name placeholder
        response << uint8(0);
        response << uint32(0);
        session->SendPacket(&response);
    }

    void HandleCreateFinal(WorldSession* session, WorldPacket& packet)
    {
        std::string name;
        uint8 skin, face, hairStyle, hairColor, facialHair;
        packet >> name >> skin >> face >> hairStyle >> hairColor >> facialHair;

        uint32 classId = 0;
        uint32 archetypeId = 0;
        if (!session->GetSessionData("avalon_class", classId) ||
            !session->GetSessionData("avalon_archetype", archetypeId))
        {
            session->SendNotification("Selecione uma classe primeiro.");
            return;
        }

        // Race fixa: High Elf = 12 (slot Fel Orc)
        constexpr uint8 RACE_AVALON_HIGH_ELF = 12;

        // Validar nome
        if (!Player::IsValidName(name.c_str()))
        {
            session->SendNotification("Nome inválido.");
            return;
        }

        // Tentar criar
        Player* player = new Player(session);
        if (!player->Create(session->GetAccountId(), name.c_str(),
                RACE_AVALON_HIGH_ELF, classId, 0, 0, 0,
                skin, face, hairStyle, hairColor, facialHair, 0))
        {
            delete player;
            session->SendNotification("Falha ao criar personagem (nome pode estar em uso).");
            return;
        }

        // Sucesso: salvar e carregar
        player->SaveToDB();
        session->SendPacket(&WorldPacket()); // placeholder - protocolo real usa SMSG_CHAR_CREATE
        LOG_INFO("module", "AvalonCharCreate: account {} created {} (class {} archetype {})",
            session->GetAccountId(), name.c_str(), classId, archetypeId);

        // Limpar seleção temporária
        session->RemoveSessionData("avalon_class");
        session->RemoveSessionData("avalon_archetype");
    }
} // namespace

void AvalonCharCreate::RegisterHandlers()
{
    // Handlers registrados em WorldSession::HandleAvalonOpcode
    // (chamado a partir de avalon-ext.dll via ProcessMessage detour)
}

void WorldSession::HandleAvalonOpcode(WorldPacket& packet)
{
    uint16 opcode = packet.GetOpcode();
    switch (opcode)
    {
        case AVALON_CMSG_CHAR_SELECT_CLASS:
            HandleSelectClass(*this, packet);
            break;
        case AVALON_CMSG_CHAR_CREATE_FINAL:
            HandleCreateFinal(*this, packet);
            break;
        default:
            LOG_DEBUG("network", "AvalonCharCreate: opcode 0x{:04X} não tratado", opcode);
            break;
    }
}

void WorldSession::SendAvalonProbe()
{
    WorldPacket data(AVALON_SMSG_PROBE);
    std::string const msg = "AVALONX";
    uint32 const counter = ++m_avalonProbeCounter;
    data << uint32(msg.size());
    data.append(msg.c_str(), msg.size());
    data << counter;
    SendPacket(&data);
    LOG_DEBUG("network", "AvalonCharCreate: probe #{} sent", counter);
}

void WorldSession::OnCharSelectEnter()
{
    // Enviar probe ao entrar no char select
    SendAvalonProbe();
}
