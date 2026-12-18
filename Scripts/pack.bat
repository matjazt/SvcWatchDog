@SET OUTPUTFOLDER=..\dist
@echo Folder %OUTPUTFOLDER% will be deleted and recreated. If you don't want this, press ctrl-c.

pause

cmake -S .. --preset x64
cmake --build ..\build --config Release --clean-first


if exist %OUTPUTFOLDER% rd /s /q %OUTPUTFOLDER%

mkdir %OUTPUTFOLDER%\SvcWatchDog
mkdir %OUTPUTFOLDER%\TestService
mkdir %OUTPUTFOLDER%\Doc

copy /y ..\build\Release\SvcWatchDog.exe %OUTPUTFOLDER%\SvcWatchDog
copy /y ..\SvcWatchDog.json %OUTPUTFOLDER%\SvcWatchDog
copy TestService.ps1 %OUTPUTFOLDER%\TestService

copy /y ..\LICENSE* %OUTPUTFOLDER%\Doc
copy /y ..\*.md %OUTPUTFOLDER%\Doc

pause