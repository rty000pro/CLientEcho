#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <memory>
#include <fstream>
#include <boost/asio/awaitable.hpp>
#include <boost/program_options.hpp>
#include <filesystem>
#include <array>

namespace asio = boost::asio;
using asio::ip::tcp;
namespace po = boost::program_options;
using boost::system::error_code;

//Coroutines
//Корутины - функции, живущие в куче. Они умеют останавливать своё
//выполнение и продолжать с того места, где остановились

asio::awaitable<void> send_req(tcp::socket& sock,const std::string get_req) {
    auto [ec, bytes] = co_await asio::async_write(
        sock,
        asio::buffer(get_req),
        asio::as_tuple(asio::use_awaitable)
    );
    if (ec) {
        std::cout << "send_req " << ec.what() << std::endl;
        
    }
    co_return;
}
asio::awaitable<size_t> read_data(tcp::socket& sock, std::string& data) {
    auto [ec, bytes] = co_await asio::async_read(
        sock,
        asio::dynamic_buffer(data),
        asio::as_tuple(asio::use_awaitable)
    );
    if (ec) {
        //std::cout << "read_data " << ec.what() << std::endl;
        //std::cout << "Read stop" << std::endl;
    }
   co_return bytes;
}
/*
<- Очередь байт в сетевой карте (X - занятое место)
[R][R][R] [R][R][X] [X][X][X] [X][X][X]
EOF - END OF FILE
*/

std::string findDATA(std::string target,const std::string& data)
{
    std::string resultDATA;

    size_t headers_end = data.find("\r\n\r\n");
    std::string headers = (headers_end != std::string::npos) ? data.substr(0, headers_end) : data;


    size_t pos = headers.find(target);
    if (pos == std::string::npos) {
        return "No Info";
    }
    pos += target.length();
    while (pos < headers.length() && (headers[pos] == ':' || headers[pos] == ' ' || headers[pos] == '\t')) {
        pos++;
    }

    size_t line_end = headers.find("\r\n", pos);
    if (line_end == std::string::npos) {
        line_end = headers.length();
    }

    resultDATA = headers.substr(pos, line_end - pos);
    return resultDATA;
}

asio::awaitable<void> session(asio::io_context& ctx,const std::string& target,const std::string& path) {
    tcp::resolver resolver(ctx);

     auto [resolve_ec, ep] = co_await resolver.async_resolve(
        target,
        "80",
        asio::as_tuple(asio::use_awaitable)
    );

    if (resolve_ec) {
            std::cerr << "\033[1;31mОшибка DNS " << target << ": " << resolve_ec.message() << "\033[0m\n\n";
            co_return;
        }

    std::string get_req =
        "GET "+ path + " HTTP/1.1\r\n"
        "Host: " + target + "\r\n"
        "Connection: close\r\n\r\n";

    tcp::socket sock(ctx);
    auto [connect_ec, connected_ep] = co_await asio::async_connect(
        sock,
        ep,
        asio::as_tuple(asio::use_awaitable)
    );

    if (connect_ec) {
        std::cerr << "\033[1;31mОшибка подключения " << target << ": " << connect_ec.message() << "\033[0m\n\n";
        co_return;
    }

    std::string data {'\0'};
    std::fill(data.begin(), data.end(), '\0');
    co_await send_req(sock,get_req);
    size_t bytes = co_await read_data(sock, data);
    std::cout << "\033[1;97mC \033[32m" + target + " \033[1;97mбайтов прочитано: \033[32m" << bytes << "\033[0m" << std::endl;

    if(!std::filesystem::is_directory("htmls"))
    {
        std::filesystem::create_directories("htmls");
    }

    std::string target_new = target;
    size_t dotPos = target_new.rfind('.');
    if (dotPos != std::string::npos) {
        target_new.erase(dotPos);
    }

    size_t l = data.find("\r\n\r\n") + 8;

    if(l == std::string::npos)
    {
        co_return;
    }

    bool SeeDataServer = true;

    if(findDATA("Location:",data).find("https:") != std::string::npos)
    {
        std::cout << "\033[1;31m         Ошибка! Неподдерживаемый редирект HTTPS!" << "\033[0m" << std::endl;
        SeeDataServer = false;

    }

    //Напоминание: Сделать вывод HTTP Подключение: 200 OK (Пример)
    //                           Время на сервере: Thu, 17 Dec 2026 15:28:30 GMT
    //                                    Хостинг: cloudflare (если нет то пусть пишет) No Info
    if(SeeDataServer)
    {
        std::ofstream file("htmls/"+ target_new + "_http_get.html");
        
        std::cout << "\033[1;97m    HTTP Подключение: \033[2;37m" << findDATA("HTTP/1.1",data) << "\033[0m" << std::endl;
        std::cout << "\033[1;97m    Время на сервере: \033[2;37m" << findDATA("Date:",data) << "\033[0m" << std::endl; 
        std::cout << "\033[1;97m             Хостинг: \033[2;37m" << findDATA("Server:",data) << "\033[0m" << std::endl;
        std::cout << "\033[1;97m             Локация: \033[2;37m" << findDATA("Location:",data) << "\033[0m" << std::endl;

        for (size_t i = l; i < data.size(); i++) 
        {
            file << data[i];
        }
    }

    std::cout << std::endl;
}
/*
Доменное имя
IP-адрес (IPv4)
DNS - domain name resolving
*/
int main(int argc, char* argv[]) 
{
    std::string host;
    std::string path;

    po::options_description desc("Allowed options");
    desc.add_options()
        ("help,h", "Show help message")
        ("host", po::value<std::string>(&host)->required(), "Server host address (example.com) or .txt file")
        ("path", po::value<std::string>(&path)->default_value("/"), "Target path on the server");

    po::positional_options_description pos;
    pos.add("host", 1);
    pos.add("path", 1);

    try {
        po::variables_map vm;
        po::store(
            po::command_line_parser(argc, argv)
                .options(desc)
                .positional(pos)
                .run(),
            vm
        );

        if (vm.count("help")) {
            std::cout << "Usage: " << argv[0] << " <host or .txt file> [path]\n\n" << desc << "\n";
            return 0;
        }
        po::notify(vm);
    } catch (const po::error& ex) {
        std::cerr << "\033[1;31mArgument error: " << ex.what() << "\033[0m" << std::endl;
        std::cerr << "\033[1;31mUsage: " << argv[0] << " <host or .txt file> [path]\033[0m\n";
        return 1;
    }

    if (!path.empty() && path.front() != '/') {
        path.insert(path.begin(), '/');
    }

    if (host.find(".txt") != std::string::npos) {
        std::ifstream filetxt(host);
        if (!filetxt.is_open()) {
            std::cerr << "\033[1;31mНе удалось открыть файл: " << host << "\033[0m\n";
            return 1;
        }

        std::vector<std::string> targets;
        std::string line;
        while (std::getline(filetxt, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (!line.empty()) {
                targets.push_back(std::move(line));
            }
        }

        asio::io_context ctx;
        for (const auto& trg : targets) {
            asio::co_spawn(ctx, session(ctx, trg, path), asio::detached);
        }

        auto start = std::chrono::steady_clock::now();
        ctx.run();
        auto end = std::chrono::steady_clock::now();

        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        std::cout << "\033[1;97mЗатраченное время: \033[32m" << ms.count() << " ms\033[0m" << std::endl;
    } 
    else 
    {
        asio::io_context ctx;
        asio::co_spawn(ctx, session(ctx, host, path), asio::detached);

        auto start = std::chrono::steady_clock::now();
        ctx.run();
        auto end = std::chrono::steady_clock::now();

        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        std::cout << "\033[1;97mЗатраченное время: \033[32m" << ms.count() << " ms\033[0m" << std::endl;
    }
}
/*
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$XXXXXXXXXX$$$$$$$XXXXXXXXXXXXX$$$$$$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:X$$$$$$$$$$$$$XXX$$$$$XX$$$$$$$XXx+.+X$$$X
X$X$$$X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$xx$XX+:xX
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$xx$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X;X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$xX$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$;X$$$$$$$$$$$$$$$$$$XX+++++X$$$$$$xX$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:X$$$$$$$$$$$$$$$$x:.:::.   :X$$$$xX$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$XXXXXXXXXXXXXXXXXXXXXXXXX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$;X$$$$$$$$$$$$$$$+;XXXXX$$XX;+$$$$xX$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$Xx;+xXXX$$$X$$$$$$$$$$$$$$$$$XXx++++;;+xX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X;X$$$$$$$$$$$$$$$:XXXXXXX$$$X X$$$xX$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X;xXX$$$$$$$$$$$$$X$$$$$$$$$$$$$$$$$$$$XXXXx;X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X;X$$$$$$$$$$$$$$X.. :+; .;+Xx;X$$$xX$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X+XXX$$$$$$$$$$$$$XX;+XXXXxXX$$$$$$$$$$$$$$$$$X+$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X:X$$$$$$$$$$$$$$+;+ ;X+; ++XXXx$$$xX$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$+XX$$$$$$$$$$$$$X$Xx+;;++++XX$$$$$$$$$$$$$$$$$$xx$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X:X$$$$$$$$$$$$$$X;+;xXX+;+XXX;X$$$xX$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X:X$$$$$$$$$$$$$$XXX;++XX;+xX+XX$$$$$$$$$$$$$$$$$x+X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:X$$$$$$$$$$$$$$$X+X.+;;XX$$X+X$$$xX$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$xXX$$$$$$$$$$$$$$X:x++X$XX:xXXXXXX$$$$$$$$$$$$$$$x+$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:X$$x;XXXXXXx;X$$$Xx;x;.+$$xX+X$$$xX$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$;X$$$$$$$$$$$$$$$$Xx+x+XxXXx$X+X;X$$$$$$$$$$$$$$$x+$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:XX++XXxX$XXXXxx$$$X+X$$$$$Xx;xXX$xx$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X+XX$$$$$$$$$$$$$$XX+Xx;++x:;XX:.xX$$$$$$$$$$$$$$$x+$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X:XxxXXXXx ;+::X+X+;;+X+XXX$X+X+x;Xxx$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$x+XX$$$$$$$$$$$$$$xXx+;+;XX;+xXXX$$$$$$$X$$$$$$$$$+XX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:X..;+;x;X;  +:xXxXXX+xXXX$X;X+XXXX;X$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$xx$$$$$$$$$XXXx++xXXx++x+x+++++xXx++++x$X$$$$$$$$$+$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:X+   ;XxX    ;x+XX$X+x++++XX;XX$$$Xx$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X+$$$$$$$$$XXX++x+xx+xxx+xxx+xxxxxx+x+XXxX$$$$$$$X+$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X:X;  .+XXxXXxxXx;XXXX$XXXXx;;;;+XX$$+XX$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$+X$$$$$$$$XXxx+xx+++xxxxxxx+x+x+xx+x+XXXX$$$$$$X;XX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X:X+XXx+XXXXXXXXxX+X+XXXx;;;;;;;;;;+X+XX$$$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X:X$$$$$$$XXxx+++xx+++++XXx++x+++++xxx$X$$$$$$X;XX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X:+X+Xx;Xx+XXxXxxX+xX+;;;;;;++++;:;;;;;xXX$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X+X$$$$$$X;xXX+xXXx;+x+:.;++;+x++XXXx:X$$$Xx+XXX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:xXXxxXX$XX$XXx$$+x;;;;;+X$$$$$$$x;;;:::X$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X+x$$$$$$XXxxXx+xxXXXXXXXXXXXXXX++xXXXx;+XXXX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:xx;     ;XXX;XXxX;;;;;X$$$Xx+x$$$X:...:X$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$Xx++;+XXX$$$$$$$$$$$$$$$$$$$$$x+xxXX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:;         xxxXXXXx;;;x$$X;:;;;::......:X$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$XXXXXXxxxxxxxxxXXX+xX$$X+XXX$$$$$$$$XXXXXXXXX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$:x     .   .XXXX$$x;;;X$$X;;:.....xx:xx;X$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$xXX$;XXX$$$$XX                      :XX$$$$$$$$$$$$$$$$$$$$:X: + ; :  .$$$$$Xx;;:x$$X:.....+......:X$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$XxxX;X$$$XX    :;xXXXXXXXXXxxxx+. .  :XX$$$$$$$$$$$$$$$$$$X:X ;+xxx+  .$$$$$x;;;;:x$$$XXxX$$$X....:X$X
X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$x+;X$$$$; .XXXX$$$$$$$$$$$$$$$$$XX  XX$$$$$$$$$$$$$$$$$$X:X :;+;;;   +X$$$x+......X$$$$$$$;.....:X$X
X$$$$$$$$$XX$XX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$XXX$$$X :XX$$$$$$$x$$$$$$XxX$$$$X  X$$$$$$$$$$$$$$$$$$$X:: X+++XXX   xX+;:X;;................:X$$$X
X$$$$$$$XXx:.....;X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$+ :$$$$$$$$$$+X$$$X+XX$$$$X. :::$$$$$$$$$$$$$$$$$X  XXXXXXXXx   .XXXX++Xxx...........XX$XX$$X
X$$$$$XX;+xxxxx+:...x$$$XXXXXXXX$$$$$$$$$X$$$$$$XXXX$$$$$$$$$$$$$$$X; ;XX;   :xXX$X$$XXXXx+.   :;X;X$$$$$$$$$$$$$$$$X  +XXXXXXXXx;    X$XX+xX$$+x....+Xx+XX$$$$$X
X$$$$$Xxxxxxx;:+x+:..+X$X+:::::::.xX:.::::::XX:.::::.;X$$$$$$$$$$X.X. ;;x:x+.    :XXXX;     :x:X;::;;;+$$$$$$$$$$$$X. +X$XXX$$$$$X;    X$X++X$$xXXXX+X$$xXX$$$$$X
X$$$$Xxxxxxxx..;xxxxxxX$$Xxxxxxxx:;;.xxxxxxXX::$$$$XX.x$$$$$$$$$$$X++:XXXxXx:.;:+XXXXX+XX+  x:XX.      X$$$$$$$$$$$; .XX$XXX$$$$$$x    x$$x;$$$XXX$$+$$$xXX$$$$$X
X$$$XXxxxx:.......+xxxx$$X+++++++:;;:+++++;.+::X$$$$X.x$$$$$$$$$$$$XX.xXXX+;;;+;XXX$$X;+xxxx+;XX       X$$$$$$$$$$x  ;X$$XX$$$$$$$+    +xx+;XX$X+$$$+$$$xX$$$$$$X
X$$$$Xxxxxx++..:++xxxxX$X+:::::::.xX:::::::.xX:.::::.;X$$$$$$$$$$$$$$$+$$$$$$$$$$+X$$$xXXXX$$$$X       X$$$$$$$XXXx++.:XXXXX$$$$X+;    XXX++$$$X;$$$+$$$xXX$$$$$X
X$$$$$X;::+xx:.;xxxxxxX$XXXXXXXX$$X$$XXXXXXXX$XXXXXXX$X$$$$$$$$$$$$$$$+$$$$$$$$$$XX$$$xX$$$$$$$+       XX$$$$$$x+++xx+: .X$$$$$Xx++:.;++XXX+$$$$;X$$+XX$xXX$$$$$X
X$$$$$Xx...:+xxxxxxxxX$$$X++X++X:+xXXxxx;X+X+++++xXxX;X$$$$$$$$$$$$$$$;X$$$$$$$$X:X$$Xx$$$$$$$$.       ;X$$$$$$x+xxxxx+: xX$$$$X.:+++xxx++XX+X$$+X$$+XX$xX$$$$$$X
X$$$$$$XX+....:;;:.+xXXX$$XX$$$$$$X$XXX$$$X$$$$XXX$$$X$$$$$$$$$$$$$$$$+;X$$$$$$XxXxxxXXx$$$$$$X        :X$$$$$$+++xxxxx+;.+xx:   :+xx+;;;++;+X$$XxX$+XX$xX$$$$$$X
X$$$$$$$$X                      ..:;+xXXXX$$$$$$$$$$$$$$$$$$$$$$$$$$$$  XX$$$xX$$XxX$XXX$xxX$$x         XX$$$$XXXx;;;+++:;:+;+;. .;;:;xx;XX+XX$$$+$$xxX$xX$$$$$$X
X$$$$$$$$$;                                       .:;+xXXXX$$$$$$$$$$X  XX$$XX+:+XXXxXXX:;XXXX          XX$$$$$$$$XXXX:xXX;xxX$$$XXXXXXx;XxxX$$$$+X$X;X$xX$$$$$$X
X$$$$$$$$$x                                                       +XX:  .X$$X +XXXXXXXxxX;:XX:          XXXXXXXXXXXXXX:XXX+xXXX$$$$$$X+x;+:X$$$XX++;;:X$xX$$$$$$X
XXXXXXXXXXX                                                        XX     XxXX:+XX$$XX+.+XXX            xXXXXXXXXXXXXXXXXxxxxXXXXXXXx+Xx+X;XXXXXXX;XXXxxXx:+X$$$X
X$$$$$$$$$X.                                     .;;;++;;;;;:.     X+      xXXXXXX+;XXXXX$+             +$$$$$$$$$$$$$$$$XxX;X$$$$$$Xx+xxXXX$$$$$$X+X$$+XXXXX;:XX
X$$$$$$$$$$;                                  :;;++++;;+++;;;;;;.  +.        +X$XX$$XXXX+               ;$$$$$$$$$$$$$$$+Xx;XX$$$$$$$$$x;xX$$$$$$$$X+XXxxX$$$$XXx
X$$$$$$$$$$X                                .;++++++++;;++;;;++++;.:          :+XX$$Xx;X;               :$$$$$$$$$$$$$$$XXX$X$$$$$$$$$$$XXX$$$$$$$$$$$$XXX$$$$$$X
X$$$$$$$$$$X.                              ;++;;;;;;;+;;++;;;++++++:           XXXXXXXXX+;              .$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$:                             ;;:..::::::..;;;;;;+++++++:        ;+x++++;+xXxxX              $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$+                            ::::::::::;:::::;;;;;+++++++   .xXXXXXXXXXXXXXXX$XXXX.          X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$X                           .:::::::::::.    .;;;;;;+++++ :XX$$$$$$$$$$$$$$$$$$$$$$X         X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$X                           .:::::::::..      .;;;;;;;;;;.X$$XXX$X$XX$XXXXXXXX$$$$$X;        x$$$$$$$$$$$$$$$$$$XXXXXXXX$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$;                          .::::::::...      :;;;;;;;;;:X$$$X XX:+;:X.:X.;x +XX$$$$x        ;$$$$$$$$$$$$$$$XXxxxxxxxxXXX$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$x                           .::::::.....    .;;;;;;;;;. ;$$$X XX:x;:.. x.+x xX$$$$$X        :$$$$$$$$$$$$$XxxxXXXxxxxXXXXX$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$X                           .::::::......      ....      X$$XXXXXXXXXXXXXXXXXX$XX$XX        .$$$$$$$$$$$$XxxXXXXXXXXXx+xXXX$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$X.                           .:::::.........             x;XX$$$$$$$XX$XX$X$$$$XXXXx         $$$$$$$$$$XXxxXxXXXxxxxxXXxxXX$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$X;                            .:::::..................     XX x::xX.x.;+ ;X xX$$x$$X         $$$$$$$$$$$XxXxXXXXxxxxxXXXxXXX$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$X                              .::::...............       XX x.:xX X:;   X xXX$+X$X         XX$$$$$$$$$XXX+X$X+xx+++xXXxXxxX$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$x:X.                               .::::...........        +XXXXXXXXXXXXXXXXX$$$$+X$X         XX$$$$$$$$$$$Xx+X$X++++x$$XxXxxX$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$X;xXX;                                   ........            +XX$$$$$$$$$$$$$$$$$$$;X$$;        xX$$$$$$$$$$$XXx+X$$X+XXXXXXxxXX$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$X.XX$$X+:                                                     :XX$$$$$$$$$$$$$$$$$$$xX$$$        +X$$$$$$$$$$XXXXX+++xXXXXXXxxXXXX$$$$$$$$$$$$$$$$$$$$$X
X$$$$XXX+;X$$$$$$$$$$XXXX    :.                                         +xXXX$$$$XXXXXXXXxxxx+XX$$.       XX$$$$$$$$$$$$XXxxxXXXXxxxXX$XXXX$$$$$$$$$$$$$$$$$$$$$X
X$$$XXX:X$$$$$XXxx+;;+xXX++xXX$+                                        +xXXX+..xXX$$XX$$$$$$$$$$X;      XXX$$X$$$$$XXXXXXX$XxXXXXXxXX$XXXXX$$$$$$$$$$$$$$$$$$$$X
X$$$Xx;X$$$$$$X:++::::..:XX$$$$;          .+XX$$XXXx; ...               ;+;:;;;.+xX+;+++;;:..             XXXXxXX$$XX+x+X++xx+xXxxxxxxxxxxXX$$$$$$$$$$$$$$$$$$$$X
X$$X++XX$$$$XXx::::::....xX$$$+            .xX$$$$$$Xx;;;;;++xXx;::.    .XXXXX::;:;+x+;.XXXX$$XXXXXXX.   .XXXXXXX$$XXXXXXXXXxXXXxxXxXXxXXXX$$$$$$$$$$$$$$$$$$$$$X
X$X:XX$$$$Xx++++++++:....xXXx                 x$$$$$$$$XX$$$XXXXx+;;;;;;+XXXXXXXXXXXX+;XX$$$$$$$$$$x:+   :Xx++++++++++xX++++++++++xX$X$$$$$$X$$$$$$$$$$$$$$$$$$$X
Xx;XX$$$$x::::::.........xxxxx:               .X$$$$$$$$$$XXXXXXXXXXXXXXXXXXx++;;;:;:XX$$$$$$$$$$X;+X++XXXX+;;;;;;;;;;;X;;;;;;;;;;+$X$$X$$$$$$$$$$$$$$$$$$$$$$$$X
;xXXX$$$$;::::::........:Xxxxx+               :XX$$$$$$$XXX$$$$$$$$$$$$XXX$$$$$$$$$$$$X$$$$$$$$$X:XXX++$X$X+;;;;;;;;;;;X;;;;;;;;;;+$XX$$$$$$$$$$$$$$$$$$$$$$$$$$X
XXX$$$$$$::::.:xXXXXxxxxxxxxxx+              xXXX$$$$$XX$$$$$$$$$$$$$$$$$XX$$$$$$$$$$$$$$$$$$$$++XX$$++$$$X+;;;;;;;;;;;X;;;;;;;;;;+XXX$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$;::.:XxxxxxxxxxxxxxxxxXx+;.   .;+XXXX$$$$$$$XX$X::;X$$$$$$$$+::X$XX$$$$$$$$$$$$$$$$$X:XXX$$$++$$$X+;;;;;;;;;;;X;;;;;;;;;;+$XX$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$X:..:XxxxxxxxxxxxxxxxX$$$$$$$$$$XX$$$$$$$$$XX$$X+:;:+$$$$$x:::;X$$XX$$$$$$$$$XXXx;;;;;xXX$$$++$$$X+;;;;;;;;;;;X;;;;;;;;;;+$XX$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$XXXXXXxxxxxXXXXXXXXXXX$$$$$$$$$$$$$$$$$$$$$X$$$$$X+:::x$x::;:X$$$$$X$$$$$$$XX;;;;;;;;;;;;+X$++$$$Xx++++++++++xXxxxxxxxxxxxXXX$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$XxxxxxxxXXxX$$$$$$$$$$$$$$$$$$$$$$$$$$X$$$$$$$$;;:::::X$$$$$$$XX$$$$$X;;;;;;;;;;;+X;;;+++$$$$+;;;;;;;;;;;Xxxxxxxxxxxx$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
 .;xXXXXX$$$$$$xxxxxxxxxxXX$$$$$$$$$$$$$$$$$$$$$$$$$X$$$$$$$$$X::;X$$$$$$$$$XX$$$$X;;+xX;;;;;;x$$$+;;:+$$$$+;;;;;;;;;;;Xxxxxxxxxxxx$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$XXXXXx;..:+xXXXXXXX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X$$$$$$$$$X:::$$$$$$$$$$XX$$$X+;XXX:x;;;;;;X$$X;;;x$$$X+;;;;;;;;;;;Xxxxxxxxxxxx$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$$$$XXx;:::;+xXXXX$$$$$$$$$$$$$XX$$$$$$XX$$$$$$$$X:::$$$X+::::xXX$$$X;;;x;XXx;;;;;;X$$X;;+$$$$+;;;;;;;;;;;Xxxxxxxxxxxx$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$$$x;XXXX+;::;++xXX$$$$$$$$$$$$$XX$$$$$$$X:::$$X:::Xx::;X$$$X;;;+XX$X+;;;;;+$$$X;+$$$$+;;;;;;;;;;;Xxxxxxxxxxxx$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$$$$$$$$$X;xX$$$$$$$X$$XXXXx+;::;++xXXX$$$XX$$$$$X:::$$x;;XXXx::X$$XX;;;;x$$$Xx;;;+XXXX$++$$$$+;;;;;;;;;;;Xxxxxxxxxxxx$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$$$$$$$$X:X$$$$$$$$$$$$$$$$$X$xxX+XXXXx+;;;;;+X$$$$$$$$X+;;;;::xX$$X++;;;;XXXX$$$X$X;;;;:+$$$$XXXXXXXXXXXXXXXXXXXXXXXX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$$$$$$X++XX$$$$$$$$$X+x$$$$$X+XX+XX$$$X$XXX+X+XXXXXXx;;;+x+++x$$$$X;X$X;;;+X$XX+;;;;;;;+++$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$$$$$X:XXXX$$$$$$$$$xXXx$$$xxX+XX$$$xx;$$$+X+XXX$$$$$$$$$XXXx+;;;:;XX$X$x;;XX$XX;;;;;+X$++$$$$xXXXxXX$$$$$$$$$$$$$X+XX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$$$$x;XX$$$$$$$$$$$$X+XxxX+X+xXXX$$$xx;X$+XxXXXX$$$$$$$$$$$$$$$$$xxX$$$$$$XXXXXXx+xXXX$$++$$$$++X++XX+xx+x++x;xxx++;;+$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$$X;xXX$$$$$$$$$$$$$$XxXxxX+XX$$$$$$X+xxxXX+X$$$$$$$$$$$$$$$$$$$$xx$$$$$$$$$$$$$$$$$$$$$++$$$$+X;X+Xx;xxxx+;x++++;xx++$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$$X;XXX$$$$$$$$$$$$$$$XXxX+XX$$$$$$$$$+X;xX+XX$$$$$$$$$$$$$$$$$$$$xx$$$$$$$$$$$$$$$$$$$$$++$$$$$$$$$$$$$$$$$$X$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$$$xxX$X$$$$$$$$$$$$$$$$$$XXX$$$$$$$$$$$XxXX+XX$$$$$$$$$$$$$$$$$$$$$xx$$$$$$$$$$$$$$$$$$$$$++$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
X$$$$$$$$$$X;XXX$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$XXXXX$$$$$$$$$$$$$$$$$$$$$$xx$$$$$$$$$$$$$$$$$$$$$++$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$X
*/