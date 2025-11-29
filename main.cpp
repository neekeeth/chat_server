//SERVER

#include <iostream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <chrono>
#include <map>
#include <ctime>
#include <thread>

#include <nlohmann/json.hpp>

//WRAPPERS

enum class Chat_request
{
    NO_REQUEST,
    READ,
    WRITE
};

int Socket (int family, int type, int protocol)
{
    int return_value {0};
    if ( (return_value = socket(family, type, protocol)) < 0) /*AF_INET - internet socket, SOCK_STREAM - stream socket - check the socket.h...*/
    /*family: AF_INET for IPv4, for IPv6 - AF_INET6*/
    {
        std::cout << "SOCKET IS NOT CREATED" << '\n';
        throw std::invalid_argument("Socket descriptor minor than zero");
    } else
    {
        std::cout << "SOCKET CREATED" << '\n';
        return return_value;
    }
}

int Bind (int server_sd, const sockaddr * server_address, socklen_t server_address_size)
{
    int return_value = bind(server_sd, server_address, server_address_size);
    if (return_value < 0)
    {
        std::cout << "INVALID BIND()" << '\n';
        throw std::invalid_argument("Bind returned value minor than zero");
    } else
    {
        std::cout << "SUCCSESSFUL BIND()" << '\n';
        return return_value;
    }
}

void Listen (int server_sd, int clients_count)
{
    if ((listen(server_sd, clients_count)) < 0)
    {
        std::cout << "INVALID Listen()" << '\n';
        throw std::invalid_argument("Listen returned value minor than zero");
    }
}

int Accept (int server_sd, sockaddr * server_address, socklen_t * server_address_size/*POINTER!*/)
{
    int client_sd {0};
    if ( (client_sd = accept(server_sd, server_address, server_address_size)) < 0)
    {
        std::cout << "INVALID Accept()" << '\n';
        throw std::invalid_argument("Accept returned value minor than zero");
    } else
    {
        std::cout << "ESTABLISHED" << '\n';
        return client_sd;
    }
}

void Write (int client_sd, const void * buffer, size_t buffer_size)
{
    if ((write(client_sd, buffer, buffer_size)) < 0)
    {
        std::cout << "INVALID Write()" << '\n';
        throw std::invalid_argument("Write returned value minor than zero");
    }
}

void Read (int client_sd, void * buffer, size_t buffer_size)
{
    if (read(client_sd, buffer, buffer_size) < 0)//converse server_address to SA bc connect requared this
    {
        throw std::invalid_argument("Read returned value minor than zero");
    }
}

void Close (int server_sd)
{
    if (close(server_sd) < 0)
    {
        std::cout << "INVALID close()" << '\n';
        throw std::invalid_argument("Close returned value minor than zero");
    }
}

#pragma pack(push, 1)
struct Standart_message
{
    std::string username {""};
    std::string message  {""};
};
#pragma pack(pop)

// Функция для преобразования Standart_message в JSON
nlohmann::json to_json(const std::vector<Standart_message> & to_send) {
    nlohmann::json serilized {nlohmann::json::array()};
    for (const auto & next : to_send)
    {
        serilized.push_back({
                             {"username", next.username},
                             {"message",  next.message }
                            });
    }
    return serilized;
}

int main()
{
    //start magic digits

    int server_port   {13};//PORT
    int clients_count {3};//count of available clients

    //end magic digits


    sockaddr_in server_address;



    socklen_t server_address_size {sizeof(server_address)};//Accept requaers the address of this
    bzero (&server_address, server_address_size);

    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);//connect to any IP addr
    server_address.sin_port = htons(server_port);



    int server_sd {Socket(AF_INET, SOCK_STREAM, 0)};

    try
    {
        Bind(server_sd, (sockaddr *)&server_address, server_address_size);
    } catch (...)
    {
        std::cerr << "The socket is not ready to bind. Wait to rebind\n";
        for (size_t i {26}; i > 0; --i)
        {
           std::this_thread::sleep_for(std::chrono::seconds(1));
            std::cerr << i-1 << " seconds remaining" << '\n';
        }
        try
        {
           Bind(server_sd, (sockaddr *)&server_address, server_address_size);
        } catch (...)
        {
            return 1;
        }
    }

    Listen (server_sd, clients_count);//transform socket to listening socket - make listenig descriptor

    int client_sd {0};//client's descriptor
    uint32_t message_id_counter {0};
    std::map <uint32_t, std::vector<uint32_t>> packs_to_users{};
    //std::map <uint32_t, Standart_message> packs_by_id {};
    std::map <uint32_t, nlohmann::json> packs_by_id {};

    while (true)
    {
        //server usually stand by this line waiting next client connecing
        try
        {
            client_sd = Accept(server_sd, (sockaddr *)&server_address, &server_address_size);
        } catch (...)
        {
            continue;
        }
        uint32_t user_id {};
        try
        {
           Read (client_sd, &user_id, sizeof(uint32_t));
        } catch (std::invalid_argument & e)
        {
            std::cerr << "INVALID USER ID\n";
            Close (client_sd);
            continue;
        }
        if (packs_to_users.find(user_id) == packs_to_users.end())
        {
            packs_to_users.insert({user_id,{}});
        }
        Chat_request request_to_server {Chat_request::NO_REQUEST};
        Read (client_sd, &request_to_server, sizeof(Chat_request));
        if (request_to_server == Chat_request::WRITE)
        {
            uint32_t message_size {};
            Read(client_sd, &message_size, sizeof(uint32_t));
            message_size = ntohl(message_size);
            std::vector<char> row_buffer(message_size);
            Read (client_sd, row_buffer.data(), message_size);
            std::string row_json (row_buffer.data(), message_size);
            try
            {
                nlohmann::json received_json {nlohmann::json::parse(row_json)};
                packs_by_id.insert({message_id_counter, received_json});
                for (auto & next : packs_to_users)
                {
                    next.second.push_back(message_id_counter);
                }
                ++message_id_counter;
            } catch (const nlohmann::json::exception& e) {
                std::cerr << "JSON error: " << e.what();
                return 1;
            }
            Close (client_sd);
        } else if (request_to_server == Chat_request::READ)
        {
            std::cout << "MSG: " << '\n';
            for (const auto & next : std::as_const(packs_to_users))
            {
                std::cout << "next.first " << next.first << '\n';
                for (const auto & next2 : next.second) std::cout << "next.second " << next2 << '\n';
            }
            std::vector<Standart_message> to_send {};
            auto user_iter = packs_to_users.find(user_id);
            if (user_iter != packs_to_users.end())
            {
                nlohmann::json j {nlohmann::json::array()};
                auto & messages_ids = user_iter->second;
                for (auto & message_id : messages_ids)
                {
                    auto message_iterator =  packs_by_id.find(message_id);
                    if (message_iterator != packs_by_id.end())
                    {
                        j.push_back(message_iterator -> second);
                    }
                }
                if (!j.empty())
                {
                    messages_ids.clear();
                } else
                {
                    uint32_t       length    {htonl(0)};
                    Write(client_sd, &length, sizeof(length));
                    continue;
                }
                try
                {
                    std::string    row_json  {j.dump()};
                    uint32_t       length    {htonl(row_json.size())};
                    Write(client_sd, &length, sizeof(length));//send a size
                    Write(client_sd, row_json.data(), row_json.size());
                    std::cout << "Sending " << row_json.data() << '\n';
                } catch (...)
                {
                    std::cerr << "BAD SEND" << '\n';
                    continue;
                }
            }

            //Close (client_sd);
        } else
        {
            std::cerr << "INVALID REQUEST" << '\n';
            Close (client_sd);
            continue;
        }
    }

    return 0;
}
