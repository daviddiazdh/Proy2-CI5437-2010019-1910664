#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <map>

#include <grpcpp/grpcpp.h>
#include "pb/connect6.grpc.pb.h"

using grpc::Channel;
using grpc::ClientContext;
using grpc::ClientReaderWriter;
using connect6::GameServer;
using connect6::PlayerAction;
using connect6::GameState;
using connect6::Point;

void playGame(std::shared_ptr<Channel> channel, std::string teamName) {
    auto stub = GameServer::NewStub(channel);
    ClientContext context;

    // Abrir el stream bidireccional
    std::shared_ptr<ClientReaderWriter<PlayerAction, GameState>> stream(
        stub->Play(&context));

    // 1. Registro del equipo
    std::cout << "🔄 Registrando equipo: " << teamName << std::endl;
    PlayerAction register_action;
    register_action.set_register_team(teamName);
    stream->Write(register_action);

    GameState state;
    // 2. Bucle principal de juego (Recibir estados del servidor)
    while (stream->Read(&state)) {
        if (state.status() == connect6::GameState_Status_WAITING) {
            std::cout << "⏳ Esperando contrincante..." << std::endl;
        } 
        else if (state.status() == connect6::GameState_Status_PLAYING) {
            if (state.is_my_turn()) {
                std::cout << "🎲 Es mi turno, papaíto. Piedras requeridas: " << state.stones_required() << std::endl;

                // Simular pensamiento (o tu IA)
                std::this_thread::sleep_for(std::chrono::milliseconds(500));

                PlayerAction move_action;
                auto* move = move_action.mutable_move();
                
                // Lógica de movimiento aleatorio (sustituir por tu heurística)
                for (int i = 0; i < state.stones_required(); ++i) {
                    Point* p = move->add_stones();
                    p->set_x(rand() % 19);
                    p->set_y(rand() % 19);
                }

                stream->Write(move_action);
                std::cout << "✅ Movimiento mandao, viejo." << std::endl;
            } else {
                std::cout << "⌛ Esperando al perdedor..." << std::endl;
            }
        } 
        else if (state.status() == connect6::GameState_Status_FINISHED) {
            std::cout << "🏁 PARTIDA FINALIZADA. Ganador: " << state.winner() << std::endl;
            break; 
        }
    }
}

int main() {
    srand(time(NULL));

    // Lee la dirección del servidor de las variables de entorno, como en Go
    char* addr_env = std::getenv("SERVER_ADDR");
    std::string target_str = (addr_env) ? addr_env : "servidor:50051";

    char* team_env = std::getenv("TEAM_NAME");
    std::string team_name = (team_env) ? team_env : "Bot_CPP_David";

    while (true) {
        std::cout << "🔄 Conectando a " << target_str << " como " << team_name << "..." << std::endl;
        
        auto channel = grpc::CreateChannel(target_str, grpc::InsecureChannelCredentials());
        playGame(channel, team_name);

        std::cout << "⏳ Reconectando en 3 segundos..." << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(3));
    }

    return 0;
}