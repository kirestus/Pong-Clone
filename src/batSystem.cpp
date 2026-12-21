#include <headers/batSystem.h>
#include <iostream>
#include <headers/command.h>

//-----------------------------------------------------------------

eBatMoveDirection BatSystem::CaclulateCurrentMoveDirection(const DataStruct& rTuple, std::shared_ptr<Bat> pBat)
{
    const eBatMoveDirection eCurrentMoveDirection = pBat->GetCurrentMoveDirection();
    const eBatMoveDirection eDesiredMoveDirection = pBat->GetDesiredMoveDirection();
    eBatMoveDirection eNewMoveDirection;

    if(pBat->GetIsAIControlled())
    {
        if ( rTuple.pBall->GetCurrentBallState() == eBallState::AtPlayer2 )//currently this only works for p2
        {
            rTuple.pBall->SetDesiredBallState(eBallState::LEFT); //TODO: find a better way to do this
        }
        
        if(rTuple.pBall->GetShape().getPosition().x< rTuple.fScreenWidth / 2)
        {
            if(rTuple.pBat2->GetPosition().y < rTuple.fScreenHeight / 2 - 100)
            {
               return eBatMoveDirection::DOWN; 
            }
            else if(rTuple.pBat2->GetPosition().y > rTuple.fScreenHeight / 2 + 100)
            {
               return eBatMoveDirection::UP; 
            }
            return eBatMoveDirection::NONE;

        }
        else if(rTuple.pBall->GetShape().getPosition().y - 90 > pBat->GetPosition().y)
        {
            return eBatMoveDirection::DOWN;
        }
        else if(rTuple.pBall->GetShape().getPosition().y + 90 < pBat->GetPosition().y)
        {
            return eBatMoveDirection::UP;
        }

        return eBatMoveDirection::NONE;
        //Check Ball Position and move accordingly instead of listening to user inputs
    }
    else
    {
        switch(eCurrentMoveDirection)
            {
                case eBatMoveDirection::NONE :
                    eNewMoveDirection = eDesiredMoveDirection;
                    break;
                case eBatMoveDirection::DOWN :
                {
                    eNewMoveDirection = pBat->IsHittingBottom(*rTuple.pView ) ? eBatMoveDirection::UP : eNewMoveDirection = eDesiredMoveDirection;
                    break;
                }
                case eBatMoveDirection::UP :
                {
                    eNewMoveDirection = pBat->IsHittingTop() ? eBatMoveDirection::NONE : eNewMoveDirection = eDesiredMoveDirection;
                    break;
                }
            }
    }

    return eNewMoveDirection;
}

//-----------------------------------------------------------------

void BatSystem::CalculateBatSpeed(const DataStruct& rTuple,std::shared_ptr<Bat> pBat, const float fDeltaT)
{
    eBatMoveDirection eNewMoveDirection = pBat->GetCurrentMoveDirection();
    const float fDistance =  (pBat->GetVelocity() * fDeltaT);
    const float fDownSpeed = (pBat->GetAccel()+fDistance) * fDeltaT;
    const float fUpSpeed = (-pBat->GetAccel()+fDistance) * fDeltaT;

    if (rTuple.pCurrentWorldState->GetCurrentGameState() == eGameState::Running)
    {
        pBat->SetPosition(sf::Vector2f(pBat->GetPosition().x, pBat->GetPosition().y + fDistance ));

        if (eNewMoveDirection == eBatMoveDirection::UP && abs(fUpSpeed) < pBat->GetTopSpeed())
        {
            pBat->ModifyVelocity( fUpSpeed * abs(pBat->GetAnalogSpeedModifier()/100.0f));
        }
        else if (eNewMoveDirection == eBatMoveDirection::DOWN && abs(fDownSpeed) < pBat->GetTopSpeed())
        { 
            pBat->ModifyVelocity( fDownSpeed * abs(pBat->GetAnalogSpeedModifier()/100.0f));
        }

        pBat->SetVelocity(pBat->GetVelocity() * pBat->GetDecayRate());
        

        if( ( pBat->IsHittingBottom(*rTuple.pView) || pBat->IsHittingTop() ))
        {
            NudgeBat(rTuple, pBat);
            pBat->SetVelocity(0.0f);
        }
        
        pBat->UpdateShapeToDesiredTransform();
    }

}

//-----------------------------------------------------------------


void BatSystem::NudgeBat(const DataStruct& rTuple , std::shared_ptr<Bat> pBat)
{
    //Nudge the bat if its at the top or bottom so it doesnt glitch out
    if( pBat->IsHittingTop() )
    {
        sf::Vector2f nudgeDown = sf::Vector2f(pBat->GetPosition().x,pBat->GetPosition().y+0.1f);
        pBat->SetPosition(nudgeDown);
    }
    else if( pBat->IsHittingBottom( *rTuple.pView ) )
    {
        sf::Vector2f nudgeUp = sf::Vector2f(pBat->GetPosition().x,pBat->GetPosition().y-0.1f);
        pBat->SetPosition(nudgeUp);
    }
}
//-----------------------------------------------------------------

std::shared_ptr<Bat> BatSystem::WhichBatShouldBallAttatchTo(const DataStruct& rTuple)
{
    if ( rTuple.pBall->GetCurrentBallState() == eBallState::AtPlayer1)
    {
        return rTuple.pBat1;
    }
    else if (rTuple.pBall->GetCurrentBallState() == eBallState::AtPlayer2)
    {
        return rTuple.pBat2;
    }

    return nullptr;
}

//-----------------------------------------------------------------

void BatSystem::HandleBallAttachements(const DataStruct& rTuple)//you spicy boy ;)
{
    if ( rTuple.pBall->GetCurrentBallState() == eBallState::AtPlayer1 )
    {
        AttachBallToBat(rTuple, rTuple.pBat1);
    }
    else
    {
        AttachBallToBat(rTuple, rTuple.pBat2);
    }

}

//-----------------------------------------------------------------

void BatSystem::AttachBallToBat(const DataStruct& rTuple, std::shared_ptr<Bat> pBat)
{
    rTuple.pBall->SetYSpeed(pBat->GetVelocity()*-1.9f);
    rTuple.pBall->SetLastHitOnSweetSpot(false);
    
    const sf::Vector2f vBatPosition = pBat->GetShape().getPosition();
    constexpr float offset = 20.0f;
    const float fOffset = pBat->GetPlayerNumber() == ePlayerNumber::PLAYER1  ? offset : offset *-1 ;
    rTuple.pBall->SetBallTranslationPosition(sf::Vector3f( vBatPosition.x + fOffset, vBatPosition.y, 0.0f));
}
