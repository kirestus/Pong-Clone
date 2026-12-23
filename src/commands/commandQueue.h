#pragma once
#include <commands/command.h>
#include <headers/dataStruct.h>
#include <queue>


class CommandQueue 
{
public:

    CommandQueue();
    ~CommandQueue();
    
    void QueueCommand(Command* pCommand);
    void ProcessCommands(const DataStruct &rTuple);

    AudioEventSpitBall* m_pAudioEventLaunchBall = new AudioEventSpitBall();
    AudioEventHitBat* m_pAudioEventHitBat = new AudioEventHitBat();
    AudioEventHitWall* m_pAudioEventHitWall = new AudioEventHitWall();

    ShootButtonCommand* m_pShootBallP1 = new ShootButtonCommand(ePlayerNumber::PLAYER1 ,eBatMoveDirection::UP);
    ShootButtonCommand* m_pShootBallP2 = new ShootButtonCommand(ePlayerNumber::PLAYER2 ,eBatMoveDirection::UP);
    

private:
    std::queue<Command*>m_Command_queue;
    Command* m_CommandArray[5];

};