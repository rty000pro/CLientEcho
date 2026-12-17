# CLientEcho

CLientEcho(CLecho) - Это простая программа отправляющая HTTP запрос на 80 порт любого сайта.

## Как работать с ним
Что бы работать с ним вам нужно иметь установленный boost и cmake.
Дальше вы заходите в папку через консоль и прописывайте команды:
```bash
cmake -S . -B build
cmake --build build
```
После вы заходите в созданную папку build, там же через консоль вы можете уже с ней работать

## Примеры команд:

Это команда отправит обычный HTTP запрос
```bash
./CLecho example.com
```
Что бы отправлять запрос например к /about вам надо:
```bash
./CLecho example.com /about
```
### ОБНОВЛЕНИЕ!!!
Теперь можно отправлять целый список ссылок через обычный .txt , вам просто надо:
```bash
./CLecho test.txt 
```
Это также работает и с /about и тому подобному:
```bash
./CLecho test.txt /about
```

 
 
 
<img width="1080" height="748" alt="182ad969bc984f79ccc8fb73ae85deca" src="https://github.com/user-attachments/assets/335fdf6e-6993-4caa-8a79-2051e27864ee" />
