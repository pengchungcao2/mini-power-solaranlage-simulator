#pragma once
class ASolarPawn;
class APlayerController;
struct FMinimalViewInfo;

namespace solarlibrary::studio
{
    bool active(const ASolarPawn& Player);
    bool info(const ASolarPawn& Player);
    int page(const ASolarPawn& Player);
    int id(const ASolarPawn& Player);
    void open(ASolarPawn& Player,int ProductId);
    void close(ASolarPawn& Player);
    void input(ASolarPawn& Player,APlayerController& Controller,bool Cursor,float X,float Y,float Seconds);
    bool camera(const ASolarPawn& Player,FMinimalViewInfo& View);
}
