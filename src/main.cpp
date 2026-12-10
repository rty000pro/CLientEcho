#include <boost/asio.hpp>
#include <iostream>
#include <string>
#include <memory>
#include <boost/program_options.hpp>
#include <array>

namespace asio = boost::asio;
namespace po = boost::program_options;
using asio::ip::tcp;
using boost::system::error_code;

//Coroutines
//Корутины - функции, живущие в куче. Они умеют останавливать своё
//выполнение и продолжать с того места, где остановилась

std::string get_req = 
    "GET / HTTP/1.1\r\n"
    "Host: google.com\r\n"
    "Connection: close\r\n\r\n";

asio::awaitable<void> send_req(tcp::socket& sock)
{
    co_await sock.async_write_some(
        asio::buffer(get_req),
        asio::use_awaitable
    );

    co_return;
}

asio::awaitable<size_t> read_data(tcp::socket& sock,std::array<char,1024>& data)
{
    size_t bytes = co_await sock.async_read_some(
     asio::buffer(data),
     asio::use_awaitable
    );
    
    co_return bytes;
}

asio::awaitable<void> session(std::string host,std::string path)
{
    auto executor = co_await asio::this_coro::executor;
    tcp::resolver resolver(executor);
    tcp::socket socket(executor);

    std::string get_req =
        "GET "+ path+" HTTP/1.1\r\n"
        "Host: " + host + "\r\n"
        "Connection: close\r\n\r\n";
    try
    {
        auto endpoints = co_await resolver.async_resolve(host, "80", asio::use_awaitable);
        co_await asio::async_connect(socket, endpoints, asio::use_awaitable);
        std::cout << "\033[1;97mConnection " + host << " port: 80\033[0m" << std::endl;

        std::array<char,1024> data;

        co_await send_req(socket);

        size_t bytes = co_await read_data(socket,data);
        std::cout << "\033[1;97mBytes read: \033[32m" << bytes << "\033[0m" <<  std::endl;
        for(size_t i = 0;i < bytes;i++)
        {
            std::cout << data[i];
        }
    }
    catch(const std::exception& ex)
    {
        std::cerr << ex.what() << std::endl;
    }
}

int main(int argc, char* argv[])
{
    std::string host;
    std::string path;

    po::options_description desc("Allowed options");

    desc.add_options()
        ("help,h", "Show help message")
        ("host", po::value<std::string>(&host)->required(), "Server host address (example.com)")
        ("path", po::value<std::string>(&path)->default_value("/"), "Target path on the server");

    po::positional_options_description pos;
    pos.add("host", 1);
    pos.add("path", 1);

    try
    {
        po::variables_map vm;
        po::store(
            po::command_line_parser(argc, argv)
                .options(desc)
                .positional(pos)
                .run(),
            vm
        );

        if (vm.count("help"))
        {
            std::cout << "Usage: ." << argv[0] << " <host> [path]\n\n" << desc << "\n";
            return 0;
        }
        po::notify(vm);
    }
    catch (const po::error& ex)
    {
        std::cerr << "\033[31mArgument error: " << ex.what() << "\033[0m" << std::endl;
        std::cerr << "Usage: ." << argv[0] << " <host> [path]\n";
        return 1;
    }

    if (!path.empty() && path.front() != '/')
    {
        path.insert(path.begin(), '/');
    }

    asio::io_context ctx;

    asio::co_spawn(ctx, session(host,path), asio::detached);

    ctx.run();

    return 0;
}
/*
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@@@@@@%*@@  =#  =#  @@%+@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@@@*@@:                 @@*#@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@=-+@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@@@        :+#@@%+-.       =@@@@@@@@@@@@@%:-=::@@::==-@::==*@::=::@#::+::#@=:-=-%%::==*#:#@+:-@-:@@::*@-:-=-@::@+:%@@*::*@@-:==::@@@@@@@@@@@@@@@@
@@@@@%      :%@@@@@@@@@@@@@@@=      -@@@@@@@@@@%:-=:=@::@@@@@::--%@:=%=:%:-@@@::#:+@@@@::@@@@#:#-::-@-:%:=:**:%@@@@::::@@@@:*+:@@-:*#::@@@@@@@@@@@@@@@@
@@@@@@    +@@@@@@%*@@@@*#@@@@@@@.   #@@@@@@@@@@%:+@#:+=:#@@@@:-@@@@:-%@@@::@@@:-%::@@@@::@@@@#::-@--@-::#@:*#:+@@@@::%:-@@-::::-@@::%::@@@@@@@@@@@@@@@@
@@@=    *@@@@@%%@@@@++@@@@%%@@@@@#     @@@@@@@@@::::-@@*:::-@::::-@:=@@@@@=:::=@@@-:::#@+:::+#:+@@--@-:@@@:#@%::::@::@@::+:#@@*:*::@@::@@@@@@@@@@@@@@@@
@#=-   @@@@@@@#*@@@@==@@@@#*@@@@@@@.  .=+@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@   .@@@@--%@@%---@@@@---%@@@--#@@@:   -@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
%+  #@@@@@%#@@@@@++++++++%@@@@%#@@@@@@. :#@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
*   :@%++#@++++%%===:--==%*+++=%#++#@*   :@@@@@%::::::@-::::@::::-@=::::@-:::::@*:@@%::@@-:::#*:@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@:  -@@--#@----=@%------%@+----%%--#@%   #@@@@@%:+@@::@-:@@@@:-@%:*=:%@@@-:@@+:@*:@*:::@:-@@@@*:+*%@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
.   :@----@@--+@@@@+--=@@@@*--@@=---@@    -@@@@%:+@@::@-:**@@:::-*@=:**%@-:@@+:@*:-:@::@:=@@@@*:@@-:@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@+   @%--*=-----#*------*%------*--#@#   @@@@@@%:+@@::@-:---@:-@@@@=:---@-:@@+:@+:-@@::@*::=:#*:==:-@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
     -@@@@@----#@@=----=@@%----@@@@@@-    -@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@:   #@@@@----#@@+----=@@%----@@@@@*   @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@.     %@@@@%%%@@@+----=@@@%%%@@@@@#     %@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@    +@@@@@@@@@%++++#@@@@@@@@@@=   =@@@@@@@@@-*@@=-@@@--@@@@#::+@---:=@@----+@-:--+@-#@@-*@-#@@=+@@=---@@@+-@@*-@@@--@@@@@---*@@-+@@==@%::=@::-:-#@@
@@@.      %@@*++++++++++++++*%@@*      %@@@@@@@%:+@@::@@=::=@@::@@@@:-@@@@@:*@:=@:=@@@@:#@@:+%:*@::-@:+@*:@@@=:@@+:@@+::-@@@@:#@-:@:=@@--%:*@@@@@:+@@@@
@@@@@@    #--=%*%=%#*=%#%-*#@--@:   *@@@@@@@@@@%::::::@%:#%:%#:#@@@@::::%@%:%@:=@::::@@:::::+%:+:*--@=::::@@@=:::::@@:*%:%@@@::::*@:=@@--@%:::@@@:+@@@@
@@@@@@:#% .----%=**=@--%=--%=--. -%=+@@@@@@@@@@%:+@@::@-::-::@::%@#@::@@@@-:@@:=@:=@@@@:#@@:+%::%@--@+:%*:@@@=:@@+:@-:-:::@@@:##:%@-:@%:+@*@@:-@@:+@@@@
@@@@@@@@@ .--+@%%-%%++@@#-%+---: =@@@@@@@@@@@@@@*%@@**@+@@@@+%@%++#@*****#*@@@*#@****#@*%@@*%@*%@@##%*@@%*@@@#*@@%*@+%@@@+%@@*@@%*@@%++%@@#==*@@@+%@@@@
@@@@@@@@@@@@=.=+::::::::::=+:.@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@@@@@@@@@@*-@@= @@%.@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@@@@@@@%#++========-----------==+*#@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@*+==========+*#@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@%+================-----------------------+%@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@%=====================+*@@@@@@@@@@@@@@@@@@@@@
@@%#+=================-------::::---:::::::::::::---:::=#@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@#===============-------------=%@@@@@@@@@@@@@@@@
*=============--:::..::---------------------------:::::::::::=*@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@#============-::-------------------+%@@@@@@@@@@@@
========-::::...--------------------------------------------:::::::-#@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@%=---======-:..---------------------------*@@@@@@@@
====-::::...:-----------------------------------------------------::::..:*%@@@@@@@@@@@@@@@@@@@@@@@@*-----===-:...-----------------+%@@@@@@@@@@@#+=#@@@@
-::::.:..:---------------------------+*#%@@@@@@@@@@@@@@@@@@%#*+=-::-----:::..:+%@@@@@@@@@@@@@@@@@#--------:::..:---------------*@@@@@@@@@@@@@@@@@@@@@@@
:..:..:-----------------------=%@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@%+::::::::..-@@@@@@@@@@@+-------::::..:---------------%@@@@@@@@@@@@@@@@@@@@@@@@@
.:..:--------------------=*@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@*=:::::...::::::::::::.::::..:--------------#@@@@@@@@@@@@@@@@@@@@@@@@@@@
:.--------------------+@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@%*-::::..:...::::....:--------------*@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
:------------------=@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@*::::::..:::----------------@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
-----------------%@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@%=::::::-------------%@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
--------------=@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@%*-::--------=@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
-------------@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
-----------@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
---------*@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
--------@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
------*@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
-----@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
---=@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
--=@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
-+@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
*@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
..;+xx+++++++++++++++++++++++++++xxxxxxxxxxx++++++++++++++++++++++xxx++xxxxxxxxxxxxxxxXXXXXXXXXXXxx++++++++++++++++++++xxxxxxXXXXXXxx+++++;;;;++++++++;;++++++++xxxxxXx+:.
:+++++++++++++++++++++++++++++++xxxxxxxxxxxxx++++++++++xxxxx++x++xx+++xxxxxxxxxxxxxxxxxxxXXXXXXXXXXxx+++++++++++++++++++xxxxxxxXXXXXXx+++++;;;;;;;;;;+;;++++++++xxxxxXXXx:
++++++++++++++++++++++++++++xxxxxxXXXXXXXXXXXXXXXXxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxXXXXXX$XXXxx+++++++++++++++++++xxxxxxXXXXXxx+++++++;;;;;;;;;++;+++++++xxxxXXXX
x+x+++++++++++++++++xxxxXXXXX$$$$$$$$$$$$$$$$$$$$$$$$$$$XXXXXxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxXXXXXXXXXXxxx+++++++++x+++++++xxxxxxxXXXXXx+++++++;;;;;;;;;;;;+++++++xxxxxXX
x+xxx+++++++++xxxxXXX$$$$$$$$$X$$XXXXXXXXXXXXXXXXX$$$$$$$$$$$$$$$XXXxxxxxxxxxxxxxxxxxxxxxxxxxxxxXXXXXX$$$XXxxxxxxxxxxxx+++++++xxxxxxXXXXXx+++++++;;;;;;;;+++++++++++xxxxxX
xxxxxxx+++xxxXXX$$$$$XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX$$$$$$$$XXxxxxxxxxxxxxxxxxxxxxxxxxxxXXXXXX$$$Xxxxxxxxxxxxxx+++++++xxxxxxXXXXxx++++++;;;;;;;++++++++++++xxxxx
xxxxxxxxxXX$$$$$XXXXXXXxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxXXXXXXXXXXX$$$$$$$$XXxxxxxxxxxxxxxxxxxxxxxxxXXXXX$$$$Xxxxxxxxxxxx++xxx++xxxxxxXXXXXXx+++;;;;;;;++;;;;;;+++++++xxxx
xxxxxxX$$$$$$XXXXXxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxXXXXXXX$$$$$$$$XXxxxxxxxxxxxxxxxxxxxxxXXXXX$$$$$XxxxxxxxxxxxxxxxxxxxxxxxxXXXXXx+++;;;;;;++++;;;++++++++++xx
xxXX$$$$$$XXXXXxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxXXXXXXX$$$$$$$XXxxxxxxxxxxxxxxxxxxxxXXXX$$$$$Xxxxxxxxxxxxxxx++xxxxxxxXXXXXx++++;;;;+++++++++++++++++xx
$$$$$$$$XXXXxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxXXXXXXX$$$$$$$XXxxxxxxxxxxxxxxxxxxXXXXXX$$$$XxxxxxxxxxxxxxxxxxxxxxxXXXXXXx+;+++++++++;;+++++++++++x
$$$$XXXXXxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxXXXX$$$$$$$$XXxxxxxxxxxxxxxxxxxXXXXX$$$$XxxxxxxxxxxxxxxxxxxxxxxxXXXXXx+;+++++++++;+++++++++++x
XXXXXXxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxXXXXXXX$$$$$$XXxxxxxxxxxxxxxxxxXXXXXX$$$$XxxxxxxxxxxxxxxxxxxxxxxXXXXXx+++++++++++++++++++++++
XXXxxxxxxxxxxxxxxxxxxxxxxxxxxxXXXXX$$$$$$$$&&&&&&&&&&&&&$$$$$$$$$$$XXXXXXXxxxxxxXXXXXX$$$$$$$XxxxxxxxxxxxxxxxXXXXXX$$$$XxxxxxxxxxxxxxxxxxxxxxxXXXXXx++++++++++++++++++++++
XXxxxxxxxxxxXXxXxxxxxxXXXXX$$$&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&$$XXXXXXXX$$$$$$XxxxxxxxxxxxxxXxXXXXX$$$$$xxxxxxxxxxxxxxxxxxxxxxXXXXXx+++++++++++++++++++++
XxxxxXXXXXXXXXXXxxXXX$$$&&&&&&&&&&&&&&&&&&&&&&&&&&X++;;;++$&&&&&&&&&&&&&&&&&&&&&&&&&&&$$XX$$$$$$XXxxxxxxxxxxxxxxxXXXXX$$$$XxxxxxxxxxxxxxxxxxxxxxXXXXXx++++++++++++++++++++
XxXxxXXXXXXXXXXXX$$&&&&&&&&&&&&&&&&&$$XXXxxxxxX&$;::::::::x&&$$$$&&&&&&&&&&&&&&&&&&&&&&&&&$$$$$$$$$XxxxxxxxxxxxxxxxXXXX$$$$$xxxxxxxxxxxxxxxxxxxxxXXXXXx+++++++++++++++++++
xxxxxXXXXXXXXX$$&&&&&&&&&&$Xx++;xx;::::::::::;$&x::.....:;$$+::::;;;++xxxx$X$$$$&&&&&&&&&&&&&&&$$$$$XXxxxxxxxxxxxxxXXXXX$$$$XxxxxxxxxxxxxxxxxxxxxXXXXXXx++++++++++++++++++
xxxxxxxxXX$$$$$&&$x;;+$$+::;;+x$&&&&&&&&&&&&&&&&X;:....:+$&&&&&&$$XXxx+++$$;::::;+X$$$$&&&&&&&&$$X$$$$XXxxxxxxxxxxxxxXXXXX$$$XXxxxxxxxxxxxxxxxxxxxXXXXXXx+++++++++++++++++
xxxxxxXX$$$$$$&&$x;::x&$$&&$Xx+;;::::::::::::::;xx::::+$X+:::;;;;++xxXX$$XXXXXx;::;X$X;::;X$$$$XxxX$$$$XXxxxxxxxxxxxxXXXXXX$$$$XxxxxxxxxxxxxxxxxxxxxXXXXXx++++++++++++++++
xxxXXXX$$$$XX$&$$&XXXXx+;::::::::::::::::::::::::;+xxxx+;::::..:::::::::::;+xX$$$XX$X::::;X$$Xxx+xXX$$$$$XXxxxxxxxxxxxxXXXX$$$$$XxxxxxxxxxxxxxxxxxxxXXXXXx++++++++++++++++
XXXXX$$XXXXXX$$$$$x;:::::::::::::::;:;;;;;;;;;;;;;;;:::::::::::::::::::::::::;;++xXXXXxxX$&&&$Xx+xXXXX$$$$XXxxxxxxxxxxxxXXXXX$$$$XxxxxxxxxxxxxxxxxxxXXXXXXx+++++++++++++++
XX$$$XXXXXXxX$$XX+:::::::::;;;;;;;;;;;;;;;;;;;;;;;;;++++;;;::::::::::::::::::::;;++x++X&&&&&&$XxxxxXXXX$$$&$XxxxxxxxxxxxXXXXXX$$$$XxxxxxxxxxxxxxxxxxXXXXXXXx++++++++++++++
XXXXXXXXXXXXX$XXx;:::::;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;::::::::::::::::::;;++xxX&&&&&$XXxxxxxXXXX$$&$$XxxxxxxxxxxXXXXXX$$$$$XxxxxxxxxxxxxxxxxXXXXXXXX++++++++++++++
XXXXXXXXXXXX$$Xx+;:;;;;:::::::;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;:;::;;;+xX&&&&&$Xx+xXxxxxXXX$$$$$XXxxxxxxxxxxXXXXXX$$$$XxxxxxxxxxxxxxxxxxXXXXXXx+++++++++++++
XXXXXXXXXXXX$$x++;;++++;;;;;;;;++xxxx++++++++++;+;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;::;;+X&&&&&XXx+xxxxxxXXXX$$$&$XXxxxxxxxxxxxXXXXX$$$XXxxxxxxxxxxxxxxxxXXXXXXXx++++++++++++
XXXXXXXXXXXX$X++++;;+xXXXX$XxXXXxxxx+++++++++++++++++++++++++;;;;;;;;;;;;;;;;;;;;::::+X&&&&&$Xx+xxxxxxXXXXX$$$$$XXxxxxxxxxxxxXXXX$$$$XxxxxxxxxxxxxxxxxxXXXXXXX++++++++++++
XXXXXXXXXXX$&x+++;;;+++++xxxxxXXXxXXXXXXXXXxx+;++;+;;;;;;;;;;;;;;;;;;;;;;;;;;;;;:::::+X&&&&&$XxxxxxxxxxxxXXX$$$$$XXxxxxxxxxxxXXXXX$$$$XxxxxxxxxxxxxxxxXXXXXXXXx+++++++++++
XXXXXXXXXX$&$x++;;;;;;+++xxxxxxxxx++;;;;;;+++;;+++++++++++;;;;;;;;;;:::;;:;;;;;;::::;+X&&&&&&$XXxxxxxxxxxXXXX$$$$$XXxxxxxxxxxXXXXXX$$$$XxxxxxxxxxxxxxxxXXXXXXXXx++++++++++
XXXXXXXXXX$&X++;;;;;;+++++xxxxx++++;;;;;;;;;;;;;;;;;;;;;;;;;;;;;+++;;::::::::;;;::::;xX&&&&&$$$$XXxxxXxXxxXXXX$$$$$XXxxxxxxxxxxXXXX$$$$XXxxxxxxxxxxxxxxXXXXXXXXx++++++++++
XXXXXXXXX$$$X;+;;++++++++++xx++++;;;;;;;;;;;;;;;;;;;;;;;;;;;;;:::::::::::::::;;;::::+x$&&&&$$X$$$XXXXXxxxxxXXX$$$$$$XxxxxxxxxxxXXXX$$$$$XxxxxxxxxxxxxxxxXXXXXXXXx+++++++++
XXXXXXX$$$$$x;+;+++++++++++++++;;;;;;;;;;;;;;;;;;;;:;;;;;;:::::::::::::::::::;;;;;:;+X&&&&$XXX$$$$$XxxxxxxxXXXX$$$$$$XXxxxxxxxxxXXXX$$$$XxxxxxxxxxxxxxxxXXXXXXXXx+++++++++
XXXXXX$XX$$X+;;;++++;;;;;;;;;;;;;;;;;;:::;;;;;;;+xx+;;:::;:::::::::::::::::::;;;++;;x$&&&&$XxxX$$&$XxxxxxxxxxXXX$$$$$XXxxxxxxxxxXXXX$$$$$XxxxxxxxxxxxxxxXXXXXXXXX+++++++++
XXXX$XXXX$$X++;;;;;;;;;;;;;;;;;;;;;;;:::::;;;;;xXXXXX+;;;;;;;;;;::::::::::::;;;;+++xX&&&&$XxxxX$$$$$XxxxxxxxxXXXX$$$$$XXxxxxxxxXXXXXX$$$$XXxxxxxxxxxxxxxxXXXXXXXXx++++++++
XX$XXXXX$$$X+;;;;;;;;;;;;;;;;;;;;;;;::::::;;;++xXXXXXx;;::;;;;;;::::::::::::;;;;;+xX$&&&&$XxxxXX$$$$$XxxxxxxxxXXXX$$$$$XxxxxxxxxXXXXXX$$$$XxxxxxxxxxxxxxxXXXXXXXXx++++++++
X$$$XXXX$$Xx+;;;;;;;;;;;;;;;;;;;;::::::::+X$$XXXXXXXXx;;;::;;;;;;:::;:::::::;;;;;;x$&&&&&XxxxxXXX$$$$$XxxxxxxxxXXXX$$$$XXxxxxxxxxXXXXX$$$$XXxxxxxxxxxxxxxXXXXXXXXX++++++++
$$$XXXXX$XX++;;;;;;;;;;;;;;;;;;;::::::::+X&&&$XXXXXXXX+;;::;;;;;;;;:::::::::;;;;;;x$&&&&$xxxxxxXXX$$$$XXxxxxxxxXXXXX$$$$XXxxxxxxXXXXXX$$$$$XxxxxxxxxxxxxxxXXXXXXXXx+++++++
$$XXXXXX$Xx++;;;;;;;;;;;;;;;;;;;:::::;xXXXX$$$XXXXXXXXX+;::;;;;;;;;;;;::::::;;;;:;x$&&&&XxxxxxxxXXX$$$$XXxxxxxxxxXXX$$$$XxxxxxxxxXXXXX$$$$$XxxxxxxxxxxxxxxXXXXXXXXx+++++++
XXXXXXXX$X++;;;;;;;;;;;;;;;;;;;:::::+Xx+;;+$&$XXXXX$$XX;:::;;;;;;;;;;;;;;;:;;;;;:;x&&&&&xxxxxxxxXXX$$$$$XxxxxxxxxXXXX$$$$XxxxxxxxxXXXX$$$$$$XxxxxxxxxxxxxxXXXXXXXXX+++++++
XXXXXXX$Xx++;;;;;;;:;;;;;;;;;;;:::+x+;::::+$&$XXXXXXXX+;:::;;;;;;;;;;;;;;::;;;;;:+X&&&&&XXxxxxxxXXXXX$$$XXxxxxxxxxXXX$$$$XxxxxxxxxXXXX$$$$$$XxxxxxxxxxxxxxxXXXXXXXXx++++++
XXXXXXX$Xx++;;;;;;;;;;:;;;;;;;;;;xx;::::;+X&&$XXXXXXXx;:::::;;;;;;;;;;;;;::;;;;:;+$&&&&$$$XxxxxxxXXXX$$$$XXxxxxxxxxXXX$$$XXxxxxxxxXXXXX$$$$$XxxxxxxxxxxxxxxXXXXXXXXx++++++
XXXXXX$$X++;;;;;;;;;;;;;;;;;;;;;;;::::::x$&&&$XXXXx++;::::::;;;;:::;:::::::;;;;;;x$&&&&$$$XxxxxxxXXXX$$$$XXxxxxxxxxXXX$$$$XXxxxxxxxXXXXX$$$$$XxxxxxxxxxxxxxXXXXXXXXx++++++
XXXXXX$$x++;;;;;;;;;;;;;;;;;;;;;:::::::;x$&&&$XXXX;;:::::::::::::::::::::::;;;;:+X&&&&$$$$XXxxxxxxxXX$$$$$XxxxxxxxxxXXX$$$XXxxxxxxxxXXXX$$$$$XxxxxxxxxxxxxxXXXXXXXXx++++++
XXXXX$$$x+;;++++++++++;;;;;;;;;;::::::::+$&&&$XXXx;:::::::::::::::::::::::;;;;;;x$&&&&$$$$$XXxxxxxxXX$$$$$XxxxxxxxxXXXX$$$XXxxxxxxxxXXXX$$$$$XxxxxxxxxxxxxxxXXXXXXXXx+++++
XXXXX$$Xx+;+xx++x++++++++;;;;;;;::::::::;x$&&$XXX+;:::::::::::::::::::::::;;;;:;X&&&&&$$XX$XXxxxxxxXXX$$$$XXxxxXXxXXXXX$$$$XxxxxxxxxXXXX$$$$$XxxxxxxxxxxxxxxxXXXXXXXx+++++
XXXXX$$Xx+;+XXXXXxxxxxxxx++++++;;::::::::+$&$$X$X+;:::;;;;;:::::::::::::::;;;;;+X&&&&&$$XX$$XxxxXXxXXX$$$$XXxxxxxxXXXXX$$$$XxxxxxxxxxXXX$$$$$XxxxxxxxxxxxxxxxXXXXXXXx+++++
XXXX$$$Xx;;x$$$$$XXxxxxxxxx+++++;:::::::;x&&$$xx;;::;;;;::::::::::::::::::;;;;;x$&&&&$$XXX$$XxxxxxxXXXX$$$XXxxxxxxXxxXXX$$$XxxxxxxxxxXXXX$$$$XxxxxxxxxxxXXXxxXXXXXXXx+++++
XXXX$$$x+;+$$&$$$$XXXxx++x++++++;;:::::;x$&&&$x;;:;;;;::::::::::::::::::::;;;;+X&&&&&$$XXX$$XxxxxxxxXXX$$$$XxxxxxxxxXXXX$$$XxxxxxxxxxXXXX$$$$$XXXXXxxxxXXxxxxXXXX$$Xx+++++
XXXX$$Xx+;+$&&&&&&$$$XXxxxx++++;;;;:;;;+$&&&&X+;;+;;;:::::::::::::::::::::;;;;+$&&&&$$XxxX$$XXxXXxxxXXXX$$$XXxxxxxxxXXXX$$$XXxxxxxXxxXXXX$$$$$XXXXXxxxxxxxxxxXXXX$$Xx+++++
XXXX$$xx;;x$&&&&&&$$$XXXXXXXXx++++;;;++X&&Xx++++++;:::::::::::::::::::::::;;;;x$&&&&$$XxXXX$XXXxxxxxXXXX$$XXxxxxxxxxxXXX$$$XXxxxXX$XXXXXX$$$&&&$XXxxxxxxxxxxxXXXXX$Xx+++++
XXX$&Xx+;;X$$$&&$$$$$$$$$$$XXxxxxx++++x$&X+;;;+++;;;::::::::::::::::::::::;;;+X&&&&&$$XxXXXXXxxxXxxxXXXX$$XXXxxxxxxxxXXX$$$XXxxxXX$$XXXX$$$$$$$$XXXXxxXxxxxxxXXXX$$Xx+++++
XXX$&Xx+;;xXX$$$$$$$$$$$$$$XXXXXxxxxxxxXXx;;;;;;:::::::::::::::::::::::::;;;;x$&&&&$$XxxXXXXXxXXXxxxXXXX$$XXxxxxxxxxxxXX$$$XxxxxX$$$x;xXX$$XX$$$$XxXXXXXxxxxxXXXXX$Xx+;;;;
XX$$$Xx+;;;++++;++++++xxxxxxxXXXxxxxxxxxxx++;;:;:::::::::::::::::::::::::;;;;x$&&&&$$XxxXXXXXxxxxxxxXXXX$$XxxxxxxxxxxXXXX$$$XXXXXXx++;;:;:;;::::;;:::;++xXXxxxxXXXXXx;;;;;
XX$&$Xx;;;++++++++++;;;;;;;;;;;;++++++++++++++;;;;;;:::::::::::::::::::::;;;+$&&&&&$$XxxXXXXXxxxxxxxXXXXXXXXxxxxxxxxxXXX$$$$$$X+;;;::;;::;;;:::::::::;;::;;+xxxXXX$Xx;;;;;
$$$$Xx+;;;++++++++++++++++;;;;;;;;;;;;;;;;;;;;;;;;;;;::::;;;:;;:::::::::;;;;x$&&&&&$XxxXXXXXXxxxxxxxXXXXXXXxXxxxxxxxXXX$&&$$x+;;;:::::::::::::::;;:::;;;;::;+++X$$$X+;;;;;
$$$$Xx;;++++++++++++++++++++++++++++++++++;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;x&&&&&$$XxxXXXXXXxxxxxxxXXXXXXxxxxxxxxXXX$&$Xxx++;;++;;:::;;::::::::;;;;+;;;;;;;;;;;x$&$x;;;;;
$$&$Xx;;xxXXXXXXXXxxxx+++++++++++++++++++++++++++++++++;;;;;;;;;;;;;;;;;;;;+X&&&&&$$xxxXXXXXxxxXXXXXXXXXXXxxxxxXXX$$Xxxx+;;;;;;;;:::;::::;;;;::::;;;++++;;;+;+++x$&&x;;;;;
$&&$X+;;+++++++++xxxxx++++++++++++++++++++++++++++++++++++++++++++++++++;;;x$&&&&$XXxxXXXXXXxxxxxxXXXXXXXXxxxXXX$$Xx+xx+xxx++;:::::+;::::;;;:;;;;;;;;+x++;;+++xxX&&&X;;;;;
&&&$X;;;+xxxxxxxxxxxx+++++++++++++++++++++++++++++++++++++++++++++++++++;;;x$&&&&XXxxxXXXXxxxxxxxXXXXXXXXxxxXX$$&$xx++++++xXx+;::::;+;::::;;;;;;;;++;+++;;;++xXX$&&&x;;;+;
&&&$x;;;+++++++++++++xxx+xxx++++++++++++++++++++++++++++++++++++++++++++;:;X$&&&$xXXxxXXXXxxXxxxxXXXXXXXXXxXXX$$$Xxx+;;++;::::::::::;;::::;;+++++;;;;;+;:;;++++X$$&X+;;;+;
&&&$x;;;++++++++++++++++++++++++++++++++++++++++++++++++xXXXx+++++++++++;:+$$&&&$x$XxXXXXxXXXxxxxXXXXXXXXXxXX$$XXXXxx++;+x+:::::::::;+;;:::;;+++xx+;;;::::;;:;+XX$$x+;;;++
&&&$x;;++xxx++++++++++++++++++++++++++++++++++++++++++++++++++++++xx+++;;:x$&&&&XX$xxXXXXxXXxxxxxXXXXXXxxxxX$&&XXXX+;;+++;;;;:;:::::;;++;:::;;++++x+;::::;;::+xXX$x++;;;;+
&&&$x++++++++++++++++++x+xx++++++++++++++++++++++++++++++++++++++++++++;;;X&&&&$x$$xxXXxxxxxxxxxXXXXXXXxxxxX$&&$X$&&$x;::::::::::::::;;++;::::;++;+++;::;;::+xxxXX;;++;;+;
&&&Xx+++++++++++++++++++++++++++++++++xxx+++++++++++++++++++++++++++++;;:+$&&&&$x$$xXXxxxxxxxxxxXXXXXXXxxxXX$$$$&&$Xx;:::::::::::.::::;;;;;::::;;:;++;::::;;+xxxXx;;++;;+;
&&$xxx+;;;;;;;++++++++++++++++++++++++++++++++++++++++++++++++++++++++;;;+$&&&&Xx$XxXxxxxxxxxxxXXXXXXXxxxXX$&&$Xx+;;::;:::::::::::::::::;;;;;;;;;:;;;;::::;;+xXXx+:;;+;;+;
&&x;+++;;;;;;;;++++++;;+++++++++++++;;;;;++;+++++++;;;+++++++++++++++;;:;x$&&&&x$$xxxxxxxxxxxxXXXXXXXxxxxXX$$XXx++;;::::::::::::::::::::::;;++++;;::;:::::;;+xXX++:;;++;+;
&$;:;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;+;;;;;;;;;;;;;;;++;;;;;;;;;+++++;;::+$&&&&$X$$xxxxxxxxxXXXXXXXXXxxxxxXX$$$XXxx+;;::::::::::::::::::::::;++++;;::::::::;+xX$X;;::;++++;
&X:::;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;++++;+;;:;x&&&&&$X&xxXxxxxxxXXXXXXXXXXxxxxxxXXXXxx+;;;:::::::::::::::::::::::++;+;;++x++++++++X$$;;;::;;+++:
&x:::;;;;;;;;+xXx;+++;;;;;;;;;;;;;+;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;+$&&&&&X$$xxXxxxxxxxXXXXXXXxxxxxxxxxxxXXXx++;;;;;;;::::;;;;::::::;;;+++++++xxxxxxXXxX$$x::;::;;+x;:
&;:::;;;;;;;+$&&&&&&+;;;;;;;;;;;;x&&+$$x;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;x&&&&&$X&X+xXxxxxxxxXXXXXXXxxxxxxxxx+xX&&&$Xxxxx++;;;;;;;;:::::.:;;;xx++++++++xxxxxX$$$x::;:.:;;+;:
$;:::;;;;;;;;;++++xx+;;;;;;;;;;;;$&&x&&x;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;+$&&&&&$$&x+X+xxxxxXXXXXXXxxxxxxxxxx++xX&&$XxxxXxxx+;;;::;;:::::.:;;;+x+++++xxxxxxxxX$&&X;:::.:;;;;:
&+::::;;;;;;;;;;;;;;;;;;;;;;;;;;+&&$X&&+;;;;;;;;;;;;X&XxXX+;;;;;;;;;++x&&&&&&$&$+X+xxxXXXXXXXXXxxxxxxxxxxxxxXX&&&$xxxxxxxx+;;;;;;;;:::::;++++++++++++x+xxX$$&&$+;;:..:;;;:
&$;:::::::;;;;;;;;;;;;;;;;;;;;;;;+x++XX;;;;;;;;;;;;+X&$$&&&x;;;;;;;+++X&&&&&&$&XX+xXxXXXXXXXXXxxxxxxxxxxx++xXX&&&&$XXxxXxx;;;;;::::::::;;;+++++++++++++xX$$&&&&X;;::.:;;::
XX$X;:::::::::::::;;+++++++;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;:;$&&&&&&$$X+xXXXXXXXXXXXxxxxxxxxxXXx++xX$&&$XXXxxxXXx+;;;:::::::::;;+++++++;++++xxxX$&&&&&$+;+::.:::;
XX&&&&$Xxxx+;;;:::::::;;++++++++++++;;;;;;;;;;;;;;;;;;;;;;;;;;;;;;:::+&&&&&&&&$xxXXXX$;+XXXxxxxxxxxxXXXXX++X$&$&$XXXXxxxxx+;;;:::;;:::::;;+++++;;++++xxX$$&&&&&&X;;::...:;
$&&&&&&&&&&&&&&&&$$$XXx+++;;++xxxxxxxx++++++++++++++++++;;;;;;;;;:::;X&&&&&&$&$XXXXX$x;xXxxxxxxxxxxxXXXXXXXx;;xxXXXXxxx+++;:::::;;;;:::::;;;;;++++++xxX$$&&&&&$Xx++x:::.:;
XX$&&&&&&&&&&&&&&&&&&&&&&&&$$$$XXXXXXxxxxxxx++++++++;;;;:::::::::::;X&&&&&&&$$$XXXX$$;+XXxxxxxXxxxXXXXXXXX$+;;+xxXXxxxx++;::::::::::::::::;;+;;;++++xXX$&&&$Xxxxxx+x+:;:;;
&&&&&&&&&&&$$$$XXXXX$$$&&&&&&&&&&&&&&&&&&&$$$$Xxx+;;;::::::::::::;x$&&&&&&&&$$XXXXX$;+XxxxxxxxxXXXXXXXXXXXXx;;+XxxXXxx++;;;:;::::::;;;:;;::;;;;;;;+xxxX$XXxxxx+++;;:;:::;:
&&&&&&&&&&&&&&&&&&&&&$$$XXXXXXXX$$&&&&&&&$x$&&&&&&&&&&&&$$Xx+++x$$XX$&&&&&&&$XXXXXXx;XxXxxxXXxXXXXXXXXXXXXxx+;+Xx+xXx++;;;;;;;;;::::;;;:;;:;;;;;;;++xx++xx+;::::+XXx;:;;;:
&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&$$$$$$$$$$$Xxx$$$&&&&&&&&&&&&&&&&&&$XXX&&&&&&&$XXXXXX;XXxxXxXXxXXXXXXXXXXXXx+xX++xx+x$X+;:::::::;;;;;:::;;:;:;;;;;;+xxxxx+;+;;;;;;;x&$+;;;::
&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&$$$XXXXXX$$&&&&&&&&$$&&&&&&&$x+xxXX+XxxxxXxXx;xXXXXXXXXXXxx++XxxXXxX&X+;;:::::::::::;:::;;:::::;;+xXXxx;X&&+:;+++;x&&x;;::;
++xxxXX$$&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&XX$$$$&&&&&&&$XxxxXXxXXxxxxxXXxxXXXXXXXXXxxxxxxXXxxXxX&$x+;+x++;;:::::::::::.::::;;+xxx+;;xX+++++x+;$&$x;::;;
$$XXxxxxxxxxxXXX$&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&$&&&&&&&&&$$x+x+xxXXXXxxxXXXXXXXX$$$XXXxxxxxxxxXXxxXXX$XXxxxxx+++;;;:::::::::;+xxxxXXxxX$X+;+++xX$x&&xx+;:;;;
$$&&$&&$$$$$XXxxxxxxXX$$&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&$&&&&&&&&&&&$+;++xXXXXxxxXXXXXXX$$$$XXXxxxxxxxxxXXxxXXxxXXx++++++;;;;;;;;;::;;+xX$$$$XXXX&&&X++++x&$X+xx;::;;:
+;;++xxxX$$$$&&$$$XXXXxxxxxXX$$&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&&X;+xxxXXXxxXXXXXX$$$$$$XXxxxxxxxxxxxXXXxxXXxxx+++;;++xx+++++;;;;+++x$$$$$$X$&&&&$$XXXXxxXXx;::;;:.
++;;;;;::::;;++xXXX$$$$$$$$$$XXXXXX$$$&&&&&&&&&&&&&&&&&&&&&$&&&&&&&&&&&&++xxxxXXXXXXX$$$$$$$$XXxxxxxxxxxxxXX$$$x+XXxxxx+;;;++++++++;;;;++++xxXX&&&&&&&&&&&&&$XXXXx+::;;:.;
xx++++;;;;;;;;;;;;:::::;;+xxXX$$$&&&&&&&&&&&&&&&&&&&&&&&&&$$&&&&&&&&&&&$;xxXXXXXX$$$$$$$$$$XXxxxxxxxxxXXXXXXX++++XXx++;;+;++;+;;;;;::;+xx+++X$&&&&&&&&&&&&$XXXXXxx::;;:.;x
+xxxx+xxx++;;;;;:::;;;;;;;;;::::::;++xxX$$&&&&&$xx$&&&&&&&$&&&&&&&&&&&&X;;xXXXX$$$$$$$$$XXxxxxxxxxxxXXXXXXXXXXx;;xXX+;;;;;;;;;;;;::::;+xx++xX&&&&&&&&&&&$XXXXXXx+:;;:..:;x
;++xxXxxx++++;;;;++++;:::::::++::::::::::::;;;++xX$$$&&&&&&&&&&$X$$&&&&x;x$$$$$$$$$$$$XXxxx++xxxxxxxxXXxxxX$$X++++Xx+;;;;::;;;;;:::::;++xxxxXXX$&&&&&$XXXXXXXXX+:;;:....:x
::;;+xXXXXXXXXxxx++;;;;::::::;+:::::::::::::::::::::::;;+x$&&&$$$$X$$&&x+$$$$$&&$$$Xxxxx+x+;;++++xx++xxxxxxxxX$x++XXx+;;;;;;;;;;;::;;xx++xXXXXXXXXXXXXXXXXXXXx;:;;:.....;+
$$XXXXXXX$$$$$$$$$&$$Xx+;;;;;++;:::::::::;;;:::::::;;;;;;;x&&$&&&$$$$$X++x$$$$$XXx++;+x+;;;;;;;;;++++xxxxxxxxXXx++xXxx+;;:;;;;;;:;;++xXX&xXXXXXXXXXXXXXXXXXx++;;:.......;+
XXXXXXXXXXX$$&&&&$$$$$&&$x+++++xxx+++++;;;;;;;;;;++Xx++++X&&&&&&&&$$$Xx++xXXx++++;;;++;;;;;;;;;;++++xxxxxxxx++xxXxxXXx+;;;;;;;:;;;+xxX&&&xxXXXXXXXXXXXXXXxxx+;;;:.;;:...+x
XXXXxxx++X$$$XXX$$$$&&&&&&$xxxxxxXxxxxxxxXXXXXXXxXXxxxxX&&&&&&&&$$$X+;;;;;;;;;;;;;;;+++;++++;;++++++xxxxxx+++;++xXXXXx++;;;;;;;;++xX$&&&&xXXXXXXXXXXXXXxxxx+;;x;.:+x:...+x
X+;+XXXXXXXXX+;+XXXXX$$$&&&&XxxxxxxxxXXXX$$$XXXxxxxxxX$&&&&&&&&$$X+::::::;;;;;::::;;;;;;++++++++++xxxxx++;;;;;;+xXxxXx++;;;;;;;++xX&&&&&&XXXXxxXXXXxXXXXxx;;x+:..:xx:..:xx
;+X$$$$&&$$XXX+;xXXXXXXXX$$$x++++++++++++++xxX$XxxxxX&&&&&&&&XXXx;:.::::;;;;;::::;;;;;;;++++xxxxxxxxxx+;;:::;;+xXX++xx++;;;;;;++xXXXXX$$&&&&$XxxxXXXXXXx;+x;:....:x+;..:xx
;+$$$$$$$$$$X++xX$$&$$XXX$$x;:::::...:::::::;x+;::;x&&&$$$$XXXx+;:.::::::::;;;;++++++++++xxxxxxxxxx++;;+;;;;;;;+;+;;+x++;;;;;++x$&&&&&&&&$XXXXXXXXXXXx+xx;;+;:...;x++:.:xx
$x+;+xxx+;;;+X$$XXX$XXXX$$x::::::........::+x;:::;$&&$$$$$$XXx;:.:::::::::;;;+xxxxXXXXXXxxXXxxxx+++++;;;;::;;;;;;;;::;;;;;+++x$&&&&$XXXXXXXXXXXXXXXxxx+:;xxx;.::.;++x;.:xx
&&&&$$$$$$$$$$$$$$$$$$&$x;::::;;;+xxx++;:;x+::::;&&$&&&&$XXx+;::.:::.::::;+++xXXXXX$$$$$$$XXxx++++xXx+;:::::;+++;;;;;;;;;;+xxxX&&&&&$XXXXXXXXXXXXXXx;.;xXXx;..:x++x+++::;:
&&&&&&&&&$$$$$$$$$$$$x+;::::.......:::;;+x+:::;x&&$$&&&$XXx+:::::::.::::;++xxXXX$$$$$$$$$$$$x+++xXxx+;;;:::::;++;;;+;;::...:;;xxX$&&&$XXXXXXXXXXX+:.:;;:....:::xXXXXxX;:;;
&&&&&&&&&&&&&&&$Xx+;;;;;;:...........:;xx;:::+$&&&&&&&$XXx;:.:::::::::;++xxXXXX$$$$$$$$$XXXxxxxxxxx+;;;;;++;;;;;++X$$x:.........:::x&&$XXXXXXXx;............:+XXXX$Xx++;+x
X$$$$$$$$$XXxxxx+++++++;:::::......::;Xx;;;;x&&&&&&&&$XXx;:::;;::::;;+++xxX$$$$$$$$$$$XXxxxxxxx+++++;;;:;;;;++&&&&$X$$$X+:......:;:..:X&XXXX+:....:::.....:+XXX$$$XX+;:+;x
;;++xxxxxxXXXXXXxxxxxXXXXXXXxx+;;;;+XX+;;;+$&&&&&&&$$XXx;;;;;;;;;;++xxxxxX$$$$$$XXXxxxxxx++++++++++;;;;;++xXXx&&&&&&&$XXXx+x;x&&&&&$;++;;;;;++;+xX&&&X::+xX$&&&$XXXx++++x+
;;;;;;;+x$$$XXXXX$$$$$$XXxxxxxxxxXxxx++++x&&&&&&&&&$$Xx;;;++++;;+++xxxxxXXXXXXxx+++xxxxx+++++;;;;++;;;+x$&XXXX$&&&&&&&&&xXX$&&&&&&$$&&&&&&&&&$Xxx$&&&&XXX$&&&$XXXXXxxxxXX+
;;;;;+x++;;;++xxxxxxxXxxXXXXXXX$Xxxxxxxx$&&&&&&&&&$$Xx+++xxx+++++xxxxxxxx++++;;;;+++++++++;;;:::;++++X$&&&&XXX&&&&&&&&$XX$&&&&&&$X$&&&&&&&&&&XXXXX&&&&&XxxXXXXXXXXXxxxxXXX
xxxx+;;;;;;;:;;;;;++++xxxXX$XxXX$XxxxxX&&&&&&&&&&$$Xx++xxx+++++++++;;;;;;;;;;;;;;;++++;;;;;;::::;xxxX$&&&&&&XX$&&&&&&XXX&&&&&&$Xx$&&&&&&&&&$$&$XXXX&&&&$XXxxXXXXXXXxxxXXXX
;;;;;;;;;;;;;;:::;;;;;;++xXx+x$$Xxxxx$&&&&&&&&&$$$x+;++++;:::::::::::;;;;;;;;;;;;;;;;;;;:::::::;xxxX$&&&&&&&&XX$&&&$XXX$&&&&$XXX$&&&&&&&&&&&&&$XXXXX&&&&$XXxxXXXXXXxxXXXXX
;;xxx+;;;;++xxxxx+;;;:;;++;;;xx;;;;+&&&&&&&&&$$Xx;:::::::.......::::::::::::;;;:::::::::::::::;+xxXX&&&&&&&&&&$X$&$xXX$&&&$XXXX&&&&&&&&&&&&&&&&$XXXXX&&&&$$XxXXXXXxxXXXXXX
xx+;;;;;;;;;;;;;;;;++++xxx+;;;::;;X&&&&&&&&$$XXx+;:::::...........::::::::::::::::::::::::;;+xxxxxX$$$&&&$$$$XXxxxxxxxxxxx++++xxxXXXXXXXXXXX$$$XX$$$$$&&$$$Xx+xXXXXXXXX$$&
++++;;;;;;;;;;;;;;++++;;;xX;;;:;+$&&&&&&$$$$XXxxxxxxx+;;:::::.......:::::::::::::::::;;+++xxxxxxx+xXXX$&&XxXxxxxxxxxx++++++++++++++xxxxxxxxXXXX$$$$$$$$$$XXXXXXXXXXXXXX&&&
xx+++++++++;;;;;xx++xx;;xx+;;;;+$&&&&&&$$$$Xxx++++++++xxxx+;;::...........:;;;:::;;;++xxxxXXXXXxx+xxXX$&$XxXXXxxxxxxxx+++++++xxxxxxxxxXXXXXXXX$$$$$$$$$$$$$$$$$$$$$XXX$&&&
XXXXXXXXXXxx+++++xxxx++Xx;;;;+X&&&&&&&&&$$XXx++;;;;++++++xxxxx+::...:..:::;;;;;;;+++xxxXXXXXXXXxx+;+++x$$xxXXXXXXxxxxxxxxxxxxxxxxxXXXXXXXXX$$$$&&&$$$$$$$$$$$$$$$$$Xx$&&&$
XxxxxxxxXXXXXXXXXxx++++++;;;+$&&&&&&&&&&&$$XXxXxx+;;;;+++++xxxxx+::::::::;;;;+++++xxxXXXXXXXXXx+;:::;;+$X+xxxxXXXXXXXXxxxxxxxxxXXXXXXX$$$$$$$$$$$&$$$$$$$$$$$$$$$$$X$&&&&X
XXXXXXXxxxxXXXXXxxX$Xx++++xX&&&&&&&&&&&&&$$XXxXxxxxx++++++xxxxxXXx;;:;;;;;++++xxxxxXXXXXXXXxx+;::...::+$$+++xxXXXXXXXXXXXXXXxxXXXXXX$$$$$$$$$$$$$XXXXX$$$$$$$$$$$$XX&&&&XX
XXXXXXXXXX$$XXX$XX$$XxxxxX&&&&&&&&&&&&&&&$$XXXXxxxxxxxxxxxxxxxXXXXx++;++++xxxxxxxxXXXXXxxx++;;:::....:+$$X+++xxxXXXXXXXXXXXXXXXXXXXX$$$$$$$$$$$XXXXXXXXX$$$$$$$$$$X$&&&$XX
+++xxxxxxX$$$$$XX$$XXxxx$&&&&&&&&&&&&&&&&&$$XXXxxxxXXXXxxxxxxxxXXXXx++++xxxxxxxxxxxxx++++++;;:::.....:+XX$X+++xxxXXXXXXXXXXXxxxxxxxxxxxxxxxxxxxxxxxxxxxxxXXxxXXXXxxXX$Xxxx
:xxxxxxxxxXxxXXX$XxxXxX$&&&&&&&&&&&&&&&&&&$$XXXxxxxXXXXxxxxxxxXxxXxx++xxxxx+++++;;;+++++++;;:::......:;xx$$$x+++xXXXXXXXXXXx::.......:.......................::..:::..::::
..:;++++xxxXXx+xxxxxx$&&&&&&&$$$&&&&&&&&&&$$XXXxxxxxxxxxxxxxxxxxxxxx+++++;;;;;;;;;++++;;;;;:::.......:;+xXX$&$XxxxxXXXXXXXXx:.........................................::..          
*/