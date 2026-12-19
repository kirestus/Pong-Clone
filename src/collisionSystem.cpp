#include <headers/collisionSystem.h>
#include<headers/gameStateSystem.h>
#include <cassert>
#include <iostream>

//static global variables 
static constexpr float g_fSWEET_SPOT_SIZE = 20.0f;


float CollisionSystem::CreateRandomAngle(const int16 maxRange)
{
    return rand() % (maxRange);
}
//----------------------------------------------------------

bool CollisionSystem::isBallCollidingWithTarget(const sf::FloatRect box1, const sf::FloatRect box2)
{
    return box1.intersects(box2);
}

//----------------------------------------------------------

bool CollisionSystem::isBallHittingWall(const sf::FloatRect box1, const std::shared_ptr<sf::View> pActiveView )
{
    const float rectTop = 0.0f;
    const float rectBottom = pActiveView->getSize().y - 15.0f;
    return box1.top >= rectBottom || box1.top <= rectTop;
}

//----------------------------------------------------------

bool CollisionSystem::isBallHittingGoal(const sf::FloatRect box1,const DataStruct &rTuple/*,const bool isPaused*/ )
{
    const float fLeftGoalPosition = 0.0f;
    const float fRightGoalPosition = rTuple.fScreenWidth;
    const float fBoxXpos = box1.left;

    if (fBoxXpos < fLeftGoalPosition )
    {
        //m_aScore[1] ++;

        return true;
    }
    else if (fBoxXpos + 15 > fRightGoalPosition)
    {   
        //m_aScore[0] ++;
        
        return true;
    }
    return false;
}

//----------------------------------------------------------

eCollisionType CollisionSystem::CheckCollisions(const DataStruct &rTuple)
{  
    const sf::FloatRect pBallHitbox = rTuple.pBall->GetShape().getGlobalBounds();
    
    //TODO: see if i cant write this to be faster, seems slow to do all the bool checks and then check the if statements but it's easy to read
    const bool bIsCollidingWithP1 = isBallCollidingWithTarget(pBallHitbox, rTuple.pBat1->GetShape().getGlobalBounds());
    const bool bIsCollidingWithP2 = isBallCollidingWithTarget(pBallHitbox, rTuple.pBat2->GetShape().getGlobalBounds());
    const bool bIsCollidingWithWalls = isBallHittingWall(pBallHitbox, rTuple.pView );
    const bool bDidPLayerScore = isBallHittingGoal(pBallHitbox,rTuple );

    //order here could matter in the rare edge case of a player hitting a wall and hitting the goal
    if ( bDidPLayerScore )
    { 
        return eCollisionType::CollisionWithGoalZone ;
    }
    else if ( bIsCollidingWithP1 )
    { 
        return eCollisionType::CollisionWithPlayer1 ;
    }
    else if ( bIsCollidingWithP2 )
    { 
        return eCollisionType::CollisionWithPlayer2 ;
    }
    else if ( bIsCollidingWithWalls )
    { 
        if (rTuple.pBall->GetShape().getPosition().y > rTuple.pRenderWindow->getSize().y / 2)
        {
            return eCollisionType::CollisionWithBottomWall;
        }
        else
        {
            return eCollisionType::CollisionWithTopWall;
        }
    }

    return eCollisionType::NoCollision ;
}

//----------------------------------------------------------

void CollisionSystem::HandleCollisions(const DataStruct &rTuple, const eCollisionType eCollidingwith,const int64 iSimFrame )
{
    if (eCollidingwith == rTuple.pBall->GetLastCollisionType())
    {
        return;
    }

    switch (eCollidingwith)
    {
    case eCollisionType::CollisionWithGoalZone:
    {
        const bool bIsleft = rTuple.pBall->GetTranslationPosition().x < rTuple.fScreenWidth/2;
        rTuple.pBall->OnScoreGoal(bIsleft);
        rTuple.pCogGameState->SetSimFrameOfLastScoredGoal(iSimFrame);
        
        const uint8 p1Score = rTuple.pCogGameState->GetScore()[0];
        const uint8 p2Score = rTuple.pCogGameState->GetScore()[1];

        if(bIsleft)
        {
            rTuple.pCogGameState->SetScore(p1Score,p2Score +1);
        }
        else
        {
            rTuple.pCogGameState->SetScore(p1Score +1,p2Score);
        }
        std::unique_ptr<GameStateSystem>pGameStateSystem = std::make_unique<GameStateSystem>();
        pGameStateSystem->ResetGame(rTuple);

        break;
    }
    case eCollisionType::CollisionWithPlayer1:
    case eCollisionType::CollisionWithPlayer2:
    {
        const bool bIsCollidingWithP1 = eCollidingwith == eCollisionType::CollisionWithPlayer1;
        const std::shared_ptr<Bat> pBat = bIsCollidingWithP1 ? rTuple.pBat1 : rTuple.pBat2 ;
        const eBallState eBallGoingDir = bIsCollidingWithP1 ? eBallState::RIGHT : eBallState::LEFT;
        const sf::Vector3f ballPosition(rTuple.pBall->GetTranslationPosition().x,rTuple.pBall->GetTranslationPosition().y,100.0f);
        
        rTuple.pBall->OnBatCollision(rTuple.fScreenHeight);

        const float fCollisionDelta = abs(rTuple.pBall->GetShape().getPosition().y - pBat->GetShape().getPosition().y) ;
        const bool bIsHittingSweetSpot = fCollisionDelta < g_fSWEET_SPOT_SIZE; 
        rTuple.pBall->SetLastHitOnSweetSpot(bIsHittingSweetSpot);

        if(eCollidingwith == eCollisionType::CollisionWithPlayer1)
        {
            rTuple.pBall->SetDesiredBallState(eBallState::HitBallLeft);
        }
        else if(eCollidingwith == eCollisionType::CollisionWithPlayer2)
        {
            rTuple.pBall->SetDesiredBallState(eBallState::HitBallRight);
        }

        pBat->SetLastHitFrame(iSimFrame);
        
        sf::Sound* pPlayThisSound = eBallGoingDir != eBallState::LEFT ? rTuple.pPlayer1SoundEffect :rTuple.pPlayer2SoundEffect;
        pPlayThisSound->setPosition(ballPosition);
        if (rTuple.pCogGameState->GetShouldPlaySFX())
        {
            pPlayThisSound->play();
        }
        break;
    }
    case eCollisionType::CollisionWithBottomWall:
    case eCollisionType::CollisionWithTopWall:
    {

        const int iLastHitWall = rTuple.pCogGameState->GetSimFrameWallWasHit();
        const int iSimFrame = rTuple.pCogGameState->GetCurrentSimFrame();

        rTuple.pBall->OnWallCollision(true, rTuple.fScreenHeight);
        bool bHitTop =  rTuple.pBall->GetDesiredBallState() == eBallState::HitTopWall;
        rTuple.pCogGameState->SetBallLastHitTop(bHitTop);


        if (rTuple.pCogGameState->GetShouldPlaySFX())
        {
            const float fPitchShift = 0.8 + (abs(rTuple.pBall->GetYSpeed()/30000));
            rTuple.pHitWallSoundEffect->setVolume(abs(rTuple.pBall->GetYSpeed()/100));
            rTuple.pHitWallSoundEffect->setPitch(fPitchShift);
            rTuple.pHitWallSoundEffect->play();
        }

        assert(iSimFrame - iLastHitWall >= 1);
        std::cout<<"HIT WALL ON "<<iSimFrame<<" LastHit On "<<iLastHitWall<<" Frames Between: "<<iSimFrame - iLastHitWall<<std::endl;
        
        rTuple.pCogGameState->SetSimFrameWallWasHit(iSimFrame);
        break;

        }
        default:
        assert("it's Fucked");
}
}


