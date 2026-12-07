#ifndef AVALON_OPCODES_H
#define AVALON_OPCODES_H

// Opcode namespace para Ashes of Avalon.
// Fora do range stock (0x0000-0x051E). Cliente stock ignora; avalon-ext.dll
// registra handlers via detour em ClientServices::ProcessMessage.
//
// Convenção: 0x0A00-0x0AFF reservados para Avalon.
// CoA/Ascension usa 0x09CF, 0x06D4-0x06D8, 0x06E3 - não colidimos.

/// Probe de handshake: servidor -> cliente no char select.
/// Payload: u32 length + string + u32 counter
#define AVALON_SMSG_PROBE              0x0A00

/// Criação de personagem — fluxo próprio (não usa CharCreate stock).
/// Servidor envia detalhes de classe (nosso DBC CharacterClassDetails).
#define AVALON_SMSG_CHAR_CLASS_DETAILS 0x0A01

/// Servidor envia archetypes (nosso DBC CharacterArchetypes).
#define AVALON_SMSG_CHAR_ARCHETYPES    0x0A02

/// Servidor envia categorias de archetype.
#define AVALON_SMSG_CHAR_ARCHETYPE_CATEGORIES 0x0A03

/// Servidor envia roles de archetype.
#define AVALON_SMSG_CHAR_ARCHETYPE_ROLES      0x0A04

/// Cliente -> servidor: seleção de classe (classId + archetypeId)
#define AVALON_CMSG_CHAR_SELECT_CLASS  0x0A10

/// Cliente -> servidor: confirmação de criação (nome + customização)
#define AVALON_CMSG_CHAR_CREATE_FINAL  0x0A11

/// Cliente -> servidor: pedido de talentos (após entrar no mundo)
#define AVALON_CMSG_TALENT_QUERY       0x0A20

/// Servidor -> cliente: árvore de talentos (serializada)
#define AVALON_SMSG_TALENT_TREE        0x0A21

/// Cliente -> servidor: aprender talento (nodeId)
#define AVALON_CMSG_TALENT_LEARN       0x0A22

/// Servidor -> cliente: talento aprendido / erro
#define AVALON_SMSG_TALENT_LEARN_RESULT 0x0A23

#endif // AVALON_OPCODES_H