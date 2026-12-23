#include <headers/gameScreen.h>
#include <headers/batSystem.h>
#include <headers/gameStateSystem.h>
#include <headers/gamePadUtils.h>
#include <headers/collisionSystem.h>
#include <string>
#include <iostream>
#include <cstdlib>
#include <ctime>


//-----------------------------------------------------------------

GameScreen::GameScreen(const DataStruct &rTuple)
{
    CreateGameScreen(rTuple);
    UpdateGamescreen(rTuple,m_hClock);
}

//-----------------------------------------------------------------

void GameScreen::CreateGameScreen(const DataStruct& rTuple)
{
    //Set values that dont need to be updated each cycle.

    //TODO: make a data class that hold this shit instead
    SetScreenCenter(CalculateScreenCenter(rTuple.pView));
    rTuple.pPlayer1SoundBuffer->loadFromFile("sfx/player1Hit.wav");
    rTuple.pPlayer2SoundBuffer->loadFromFile("sfx/player2Hit.wav");
    rTuple.pHitWallSoundBuffer->loadFromFile("sfx/wallHit.wav");
    rTuple.pScoreGoalSoundBuffer->loadFromFile("sfx/goalScored2.wav");
    rTuple.pYouWinSoundBuffer->loadFromFile("sfx/goalScored.wav");
    rTuple.pSpitBallSoundBuffer->loadFromFile("sfx/spitBall.wav");

    rTuple.pVectorFont->loadFromFile("fonts/Vector.ttf");
    rTuple.pMessageText->setFont(*rTuple.pVectorFont);
    rTuple.pMessageText->setFillColor(sf::Color::White);
    rTuple.pMessageText->setOrigin(rTuple.pMessageText->getLocalBounds().getSize().x/2,rTuple.pMessageText->getLocalBounds().getSize().y/2);
    rTuple.pMessageText->setPosition(sf::Vector2f(rTuple.fScreenWidth/2, rTuple.fScreenHeight/2) ); // should set this in the middle of the screen will do later
    
    rTuple.pScoreText->setFont(*rTuple.pVectorFont);
    rTuple.pScoreText->setFillColor(sf::Color(255,255,255,200));
    rTuple.pScoreText->setOrigin(rTuple.pScoreText->getLocalBounds().getSize().x/2,rTuple.pScoreText->getLocalBounds().getSize().y/2);
    rTuple.pScoreText->setPosition(sf::Vector2f(rTuple.fScreenWidth/2, 50.0f) ); // should set this in the middle of the screen will do later

    CreateMiddleLine(rTuple);
    SetScoreText(rTuple.pCogGameState->GetScore()[0],rTuple.pCogGameState->GetScore()[1]);
    srand(time(0));
    //calling reset here to make sure the paddles start out in the right position
    rTuple.pCurrentWorldState->SetCurrentGamestate(eGameState::Reset);
}

//-----------------------------------------------------------------

sf::Vector2f GameScreen::CalculateScreenCenter(const std::shared_ptr<sf::View> pView)
{
    sf::Vector2f vScreenCenter;
    vScreenCenter.x = pView->getSize().x/2;
    vScreenCenter.y = pView->getSize().y/2;

    return vScreenCenter;
}

//-----------------------------------------------------------------

static uint16 CalculateFrameRate(const DataStruct& rTuple)
{
    if(!rTuple.pRenderWindow->hasFocus())
    {
        return 5;
    }
    else if ( rTuple.pCurrentWorldState->GetCurrentGameState() != eGameState::Running )
    {
        return 60;
    }
    else
    {
        return 240;
    }
}

//-----------------------------------------------------------------

int GameScreen::UpdateGamescreen(const DataStruct& rTuple, sf::Clock &rGameClock)
{
    rTuple.pGameMusic->pause();
    rTuple.pGameMusic->setLoop(true);

    rTuple.pRenderWindow->setMouseCursorVisible(false);
    rTuple.pRenderWindow->setView(*rTuple.pView);
    
    std::shared_ptr<CommandQueue> pCommandQueue = std::make_shared<CommandQueue>();
    std::unique_ptr<InputHandler> pInputHandler = std::make_unique<InputHandler>();


    while (rTuple.pRenderWindow->isOpen())
    {

        const int64 iSimFrame = rTuple.pCogGameState->GetCurrentSimFrame();
        const float fDeltaT = rGameClock.restart().asSeconds();
        const float fFps = 1.0f / fDeltaT;
        //std::cout << fFps << " Frames Per Second: \n";
        
        GameStateSystem::DetermineGameState(rTuple);
        rTuple.pRenderWindow->setFramerateLimit(CalculateFrameRate(rTuple));
        
        const bool bIsRunning = rTuple.pCurrentWorldState->GetCurrentGameState() == eGameState::Running;
        const bool bIsGameOver = rTuple.pCurrentWorldState->GetCurrentGameState() == eGameState::GameOver;

        
        if (rTuple.pCurrentWorldState->GetCurrentGameState() == eGameState::Boot 
        || rTuple.pCurrentWorldState->GetCurrentGameState() == eGameState::GameOver )
        {
            GameStateSystem::ResetGame(rTuple);
        }

        if(bIsGameOver)
        {
            if(rTuple.pDesiredWorldState->GetDesiredGameState() == eGameState::Reset)
            {
                rTuple.pCogGameState->SetScore(0,0); 
                UpdateScoreText(rTuple);
            }
        }

        
        std::unique_ptr<BatSystem> pBatSystem = std::make_unique<BatSystem>();
        std::unique_ptr<PadUtils> pPadUtils = std::make_unique<PadUtils>();
        std::unique_ptr<CollisionSystem> pCollisionSystem = std::make_unique<CollisionSystem>();


        std::shared_ptr<Bat> pBatArray[2]{rTuple.pBat1,rTuple.pBat2};

        for(size_t i = 0 ; i < 2 ; i++)
        {
            eBatMoveDirection BatMoveDirection = pBatSystem->CaclulateCurrentMoveDirection(rTuple,pBatArray[i]);
            pBatSystem->CalculateBatSpeed(rTuple,pBatArray[i], fDeltaT);
            pBatArray[i]->SetCurrentMoveDirection(BatMoveDirection);
        }

        if (bIsRunning)
        {
            rTuple.pBall->UpdateBallPosition(fDeltaT/10.0f, !bIsRunning ); //TODO: make this feel good in the actual values with dividing by 10
        
            const eCollisionType eCollidingWith = pCollisionSystem->CheckCollisions(rTuple);

            ShakeScreen(rTuple,0.25f, eCollidingWith);

            if (eCollidingWith != GetLastCollisionType() && bIsRunning )
            {
                pCollisionSystem->HandleCollisions(rTuple, eCollidingWith, iSimFrame);
                SetLastCollisionType(eCollidingWith);

                if (eCollidingWith == eCollisionType::CollisionWithGoalZone && !bIsGameOver )
                {
                    if ( rTuple.pCogGameState->GetisWinConditionMet() )
                    {
                        rTuple.pDesiredWorldState->SetDesiredGamestate(eGameState::GameOver);
                        if (rTuple.pCogGameState->GetShouldPlaySFX())
                        {
                            rTuple.pYouWinSoundEffect->play();  
                        }
                    }
                    else if (rTuple.pCogGameState->GetShouldPlaySFX() )
                    {
                        rTuple.pScoreGoalSoundEffect->play();
                    }
                }
                else if (eCollidingWith == eCollisionType::CollisionWithPlayer1 || eCollidingWith == eCollisionType::CollisionWithPlayer2 )
                {
                    pCommandQueue->QueueCommand(pCommandQueue->m_pAudioEventHitBat);
                }
                else if (eCollidingWith == eCollisionType::CollisionWithTopWall || eCollidingWith == eCollisionType::CollisionWithBottomWall )
                {
                    pCommandQueue->QueueCommand(pCommandQueue->m_pAudioEventHitWall);
                }
            }
            else
            {
                SetLastCollisionType(eCollisionType::NoCollision);
            }
            rTuple.pBall->DetermineBallState();
        }
        

        

        std::shared_ptr<Bat> pBat =  pBatSystem->WhichBatShouldBallAttatchTo(rTuple);
        if(pBat != nullptr)
        {
            pBatSystem->AttachBallToBat(rTuple,pBat);
        }

        if(rTuple.pBall->GetDesiredBallState() == eBallState::GoalOnPlayer1 || rTuple.pBall->GetDesiredBallState() == eBallState::GoalOnPlayer2)
        {
            SetScoreText(rTuple.pCogGameState->GetScore()[0],rTuple.pCogGameState->GetScore()[1]);
            UpdateScoreText(rTuple);
        }

        if(rTuple.pBall->GetCurrentBallState()==eBallState::AtPlayer1 || rTuple.pBall->GetCurrentBallState()==eBallState::AtPlayer2)
        {
            if( pBat->GetIsAIControlled() )
            {
                pCommandQueue->QueueCommand(pCommandQueue->m_pShootBallP1);
                pCommandQueue->QueueCommand(pCommandQueue->m_pShootBallP2);
            }

        }

        if(rTuple.pBall->GetCurrentBallState()==eBallState::ServeBall)
        {
            pCommandQueue->QueueCommand(pCommandQueue->m_pAudioEventLaunchBall);
        }
        

        const bool bUpdatedUiText = UpdateUIText( bIsGameOver, !bIsRunning, rTuple );

        DimMiddleLine(rTuple, bUpdatedUiText || rTuple.pCogGameState->IsScreenShaking());

        if(rTuple.pBat1->GetLastHitFrame() > rTuple.pBat2->GetLastHitFrame())
        {
            rTuple.pBat1->UpdateHitVFX(iSimFrame,rTuple.pBall->IsLastHitOnSweetSpot());
        }
        else if(rTuple.pBat1->GetLastHitFrame()>0)
        {
            rTuple.pBat2->UpdateHitVFX(iSimFrame,rTuple.pBall->IsLastHitOnSweetSpot());  
        }

        HandleEvents(rTuple, pCommandQueue, pInputHandler);
        RenderElements(rTuple);
        
        rTuple.pRenderWindow->display();
        if(bIsRunning)
        {
            rTuple.pBall->UpdateBallTrail( iSimFrame );
            rTuple.pCogGameState->IncrimentSimFrame();
        }
    }

    return 1;
}


//----------------------------------------------------------

std::string GameScreen::SetScoreText(const uint8 &iPlayer1Score, const uint8 &iPlayer2Score)
{
   return std::to_string(iPlayer1Score)+"-"+ std::to_string(iPlayer2Score);
}

//----------------------------------------------------------

void GameScreen::UpdateScoreText(const DataStruct& rTuple)
{
    const std::string scoreString = GameScreen::SetScoreText(rTuple.pCogGameState->GetScore()[0],rTuple.pCogGameState->GetScore()[1]);
    rTuple.pScoreText->setString(sf::String(scoreString));
    if ( m_lLastGoalScoredFrame+30 >= rTuple.pCogGameState->GetCurrentSimFrame() )
    {
        rTuple.pScoreText->scale(sf::Vector2f(1.0025f,1.0025f));
        rTuple.pScoreText->setFillColor(sf::Color(255,255,255,255));
    }
    else
    {
        rTuple.pScoreText->setScale(sf::Vector2f(1.0f,1.0f));
       rTuple.pScoreText->setCharacterSize(80.0f); 
       rTuple.pScoreText->setFillColor(sf::Color(255,255,255,150));
       rTuple.pScoreText->setLetterSpacing(0.4f);
    }
    rTuple.pScoreText->setOrigin(rTuple.pScoreText->getLocalBounds().getSize().x/2,rTuple.pScoreText->getLocalBounds().getSize().y/2);
}

//------------------------------------------------------------

void GameScreen::UpdateHudText(const DataStruct& rTuple, const std::string sDesiredText)
{
    rTuple.pMessageText->setString(sf::String(sDesiredText));
    rTuple.pMessageText->setOrigin(rTuple.pMessageText->getLocalBounds().getSize().x/2,rTuple.pMessageText->getLocalBounds().getSize().y/2);
    rTuple.pMessageText->setCharacterSize((rTuple.fScreenHeight)*0.075f);
}

//-----------------------------------------------------------

bool GameScreen::UpdateUIText(const bool bIsGameOver, const bool bIsPaused, const DataStruct& rTuple )
{
    sf::Color fadeInColor(255,255,255,GetTextFadeTimer().getElapsedTime().asSeconds()*100.0f);

    const bool bIsDebugging = rTuple.pDebugText->GetIsDebuggingGameState() || rTuple.pDebugText->GetIsDebuggingBallState();

    if(bIsDebugging)
    {
        if(rTuple.pDebugText->GetIsDebuggingGameState())
        {
            UpdateHudText(rTuple,std::string(rTuple.pDebugText->DebugTextGameState(rTuple.pCurrentWorldState->GetCurrentGameState())));

        }
        else
        {
            UpdateHudText(rTuple,std::string(rTuple.pDebugText->DebugTextBallState(rTuple.pBall->GetCurrentBallState())));
        }
    }
    else
    {
        if (GetTextFadeTimer().getElapsedTime().asSeconds()*100.0f < 225.0f ) 
        {
            rTuple.pMessageText->setFillColor(sf::Color(255,255,255,m_TextFadeOutTimer.getElapsedTime().asSeconds()*100.0f));
        }

        if (bIsGameOver && rTuple.pCogGameState->GetLastGoalScoredOnP1())
        {
            UpdateHudText(rTuple,std::string("PLAYER 2 WINS!:"));
        }
        else if (bIsGameOver && !rTuple.pCogGameState->GetLastGoalScoredOnP1())
        {
            UpdateHudText(rTuple,std::string("PLAYER 1 WINS!:"));
        }
        else if (bIsPaused && !bIsGameOver)
        {
            UpdateHudText(rTuple,std::string("PAUSED"));
        }
        else if (rTuple.pBall->GetCurrentBallState() == eBallState::AtPlayer1 && rTuple.pBat1->GetIsAIControlled()==false )
        {
            if(rTuple.pCogGameState->GetScore()[0] < 1)
            {
                UpdateHudText(rTuple,"PRESS [F] TO SERVE:");
            }
            else
            {
                UpdateHudText(rTuple,"PLAYER 1 SCORES!:");
            }
        }
        else if (rTuple.pBall->GetCurrentBallState() == eBallState::AtPlayer2 )
        {
            if(rTuple.pCogGameState->GetScore()[1] <= 1 && rTuple.pBat2->GetIsAIControlled()==false)
            {
                UpdateHudText(rTuple,"PRESS [/] TO SERVE:");
            }
            else
            {
                UpdateHudText(rTuple,"PLAYER 2 SCORES!:");
            }
        }
        else if (!rTuple.pCogGameState->GetShouldPlaySFX())
        {
            UpdateHudText(rTuple,"SOUND MUTED:");
        }
        else
        {

            m_TextFadeOutTimer.restart();
            rTuple.pMessageText->setFillColor(sf::Color(255,255,255,0));
            return false;
        }
    }
    
    return true;
}

//------------------------------------------------------------


void GameScreen::ShakeScreen(const DataStruct &rTuple, const float fMagnitude, const eCollisionType eJustHit )
{
    const int64 iSimFrame = rTuple.pCogGameState->GetCurrentSimFrame();
    static constexpr int8 iTotalSlamFrames = 15;
    static const sf::Vector2 vForceScalingRatio(10,5);
    static constexpr uint16 fForceScale = 600;
    static const sf::Vector2f vScaledForces(vForceScalingRatio.x*fForceScale,vForceScalingRatio.y*fForceScale);

    if (rTuple.pCurrentWorldState->GetCurrentGameState() != eGameState::Running)
    {
        rTuple.pCogGameState->SetIsScreenShaking(false);
        return;
    }

    const sf::Vector2f vSlamForce = sf::Vector2f(fMagnitude*rTuple.pBall->GetXSpeed()/vScaledForces.x,fMagnitude*rTuple.pBall->GetYSpeed()/vScaledForces.y);

    if (eJustHit == eCollisionType::CollisionWithBottomWall ||eJustHit == eCollisionType::CollisionWithTopWall)
    {
        rTuple.pCogGameState->SetIsScreenShaking(true);
        m_iLastShakeFrame = iSimFrame;
    }
    else if ( eJustHit == eCollisionType::CollisionWithPlayer1 || eJustHit == eCollisionType::CollisionWithPlayer2 )
    {
        m_iLastShakeFrame = iSimFrame;
        rTuple.pCogGameState->SetIsScreenShaking(true);
    }

    if( m_iLastShakeFrame + (iTotalSlamFrames) > iSimFrame && m_iLastShakeFrame > 0)
    {
        rTuple.pView->move(sf::Vector2f(vSlamForce.x*-1.0,vSlamForce.y*1.0));
    }
    else if (m_iLastShakeFrame + iTotalSlamFrames < iSimFrame)
    {
        rTuple.pView->setCenter(sf::Vector2f(rTuple.fScreenWidth/2,rTuple.fScreenHeight/2));
        rTuple.pCogGameState->SetIsScreenShaking(false);
    }

    rTuple.pRenderWindow->setView(*rTuple.pView);
}

//------------------------------------------------------------

void GameScreen::CreateMiddleLine(const DataStruct& rTuple)
{
    static const float lineHeight = (rTuple.fScreenHeight/m_iNumberOfLines)/2.0f;
    static const float lineThickness = 7.5f;

    for (int8 i = m_iNumberOfLines; i >= 0; i--)
    {
        m_DashedLineRect[i].setSize(sf::Vector2f(lineThickness,lineHeight));
        m_DashedLineRect[i].setOrigin(sf::Vector2f(m_DashedLineRect[i].getSize().x/2,0.0f));
        m_DashedLineRect[i].setFillColor(sf::Color( 255,255,225,100));
        m_DashedLineRect[i].setPosition(sf::Vector2f(rTuple.fScreenWidth/2.0f+7.5f, i*2.0f *lineHeight - lineHeight*0.5f ));
    }
}

//------------------------------------------------------------

void GameScreen::DimMiddleLine(const DataStruct& rTuple, const bool bShouldDimLine)
{
    static const uint8 iDimValue = 45;
    static const uint8 iFullOpacityValue = 100;
    for (int8 i = m_iNumberOfLines; i >= 0; i--)
    {
        if (bShouldDimLine)
        {
            m_DashedLineRect[i].setFillColor(sf::Color( 255,255,225,iDimValue));
        }
        else if(!bShouldDimLine)
        {
            float iNewAlpha = m_DashedLineRect[i].getFillColor().a +1 ;
            if (iNewAlpha <= iFullOpacityValue )
            {
                m_DashedLineRect[i].setFillColor(sf::Color( 255,255,225,iNewAlpha));
            }
            else
            {
                m_DashedLineRect[i].setFillColor(sf::Color( 255,255,225,iFullOpacityValue));
            }
        }
    }
}

//------------------------------------------------------------

void GameScreen::SetBoundryEdgeShapes(const DataStruct& rTuple)
{
    const bool bLastHitTop = rTuple.pCogGameState->GetDidBallLastHitScreenTop();

    sf::RectangleShape* pShape = bLastHitTop ? m_sTopEdge : m_sBottomEdge;

    constexpr float iBounceOffsetLengthY = 50.0f / GameScreen::m_iBounceVFXArrayLength;
    const float iBounceOffsetLengthX = rTuple.fScreenWidth / GameScreen::m_iBounceVFXArrayLength;

    for(int8 i = m_iBounceVFXArrayLength; i >= 0; i --)
    {
        const sf::Vector2f impactSize{500.0f+iBounceOffsetLengthX*i, iBounceOffsetLengthY * i};
        pShape[i].setSize(impactSize);

        pShape[i].setOrigin(impactSize.x/2,impactSize.y/2);


        if(bLastHitTop)
        {
            pShape[i].setPosition(sf::Vector2f(rTuple.pBall->GetShape().getPosition().x, 0.0f));

        }
        else
        {   
            pShape[i].setPosition(sf::Vector2f(rTuple.pBall->GetShape().getPosition().x, rTuple.fScreenHeight ));
        }
    }
}

//------------------------------------------------------------

void GameScreen::UpdateWallBounceVFX(const DataStruct& rTuple, uint8 iTotalFramesVisible)
{
    const int iFrameLastHitWall = rTuple.pCogGameState->GetSimFrameWallWasHit();
    const int iSimFrame = rTuple.pCogGameState->GetCurrentSimFrame();

    if (iTotalFramesVisible + iFrameLastHitWall > iSimFrame )
    {       
        const uint8 fMaxEffectOpacity = 40 ;
        const bool bLastHitTop = rTuple.pCogGameState->GetDidBallLastHitScreenTop();

        sf::RectangleShape* pFXShape = bLastHitTop ? m_sTopEdge : m_sBottomEdge;

        const sf::Color pLastColor = rTuple.pBall->GetTrailShapeArray()[0].getFillColor();
        for(int8 i = GameScreen::m_iBounceVFXArrayLength; i >= 0 ; i--)
        {
            const uint8 iPercentageLeft = ((iFrameLastHitWall + iTotalFramesVisible - iSimFrame ) * 100) / iTotalFramesVisible;
            
            //Create a linear alpha falloff for each cascading box
            constexpr float AlphaFalloffPerBox = 0.99 ;
            constexpr float fMinAlphaValue = 0.2f ;
            const float fAlphaFalloff = (AlphaFalloffPerBox * i / GameScreen::m_iBounceVFXArrayLength ) + (1.0f + fMinAlphaValue - AlphaFalloffPerBox ) ; // TODO: write a clamp function
            const uint8 fEffectOpacity = (fMaxEffectOpacity * fAlphaFalloff * iPercentageLeft / 100)  ;
            const sf::Color fillColor = sf::Color(pLastColor.r,pLastColor.g,pLastColor.b,fEffectOpacity);
            pFXShape[i].setFillColor(fillColor);   
        }
    }

}

//------------------------------------------------------------

void GameScreen::HandleEvents(const DataStruct& rTuple,const std::shared_ptr<CommandQueue>& pCommandQueue, const std::unique_ptr<InputHandler>& pInputHandler)
{
    sf::Event event;
    while (rTuple.pRenderWindow->pollEvent(event))
    {
        if (event.type == sf::Event::Closed)
        {
            rTuple.pRenderWindow->close();
        }

        Command* command = pInputHandler->HandleInput( &event, rTuple.pCogGameState->GetisWinConditionMet());
        if (command) 
        {  
            command->execute(rTuple);
        }
    }
    pCommandQueue->ProcessCommands(rTuple);
}

//------------------------------------------------------------

void GameScreen::RenderElements(const DataStruct& rTuple)
{
rTuple.pRenderWindow->clear();

    for(int8 i = m_iNumberOfLines; i>=0 ; i--)
    {
        rTuple.pRenderWindow->draw( m_DashedLineRect[i] );
    }

    rTuple.pRenderWindow->draw( *rTuple.pMessageText );
    rTuple.pRenderWindow->draw( *rTuple.pScoreText );

    if (rTuple.pBall->GetCurrentBallState() != eBallState::AtPlayer1 && 
    rTuple.pBall->GetCurrentBallState() != eBallState::AtPlayer2 )
    {
        for (int8 i = rTuple.pBall->GetTrailShapeArrayLength(); i >= 0; i --)
        {
            rTuple.pRenderWindow->draw( rTuple.pBall->GetTrailShapeArray()[i] );
        }
    }
    
    for(int8 i = m_iBounceVFXArrayLength; i >= 0; i --)
    {
        const int iCurrentSimFrame = rTuple.pCogGameState->GetCurrentSimFrame();
        const int iSimFrameBallWasHit = rTuple.pCogGameState->GetSimFrameWallWasHit();

        constexpr int iTotalFramesBounceEffectUpdates = 100;

        if (iSimFrameBallWasHit + iTotalFramesBounceEffectUpdates > iCurrentSimFrame 
        && iCurrentSimFrame > iTotalFramesBounceEffectUpdates)
        {

            if(rTuple.pCogGameState->GetCurrentSimFrame() == rTuple.pCogGameState->GetSimFrameWallWasHit())
            {
                SetBoundryEdgeShapes(rTuple);
            }

            UpdateWallBounceVFX(rTuple,iTotalFramesBounceEffectUpdates);
            
            if(rTuple.pCogGameState->GetDidBallLastHitScreenTop())
            {
                rTuple.pRenderWindow->draw(m_sTopEdge[i]);
            }
            else
            {
                rTuple.pRenderWindow->draw(m_sBottomEdge[i]);
            }
        }

    }

    if (rTuple.pCurrentWorldState->GetCurrentGameState() == eGameState::Running)
    {
        // only render paddles, ball, and vfx while the game is running
        for (int8 i = rTuple.pBat1->GetBatVFXArrayLength(); i >= 0; i -- )
        {
            rTuple.pRenderWindow->draw( rTuple.pBat1->GetBatVFXShapeArray()[i]);
            rTuple.pRenderWindow->draw( rTuple.pBat2->GetBatVFXShapeArray()[i]);
        }

        rTuple.pRenderWindow->draw( rTuple.pBat1->GetShape());
        rTuple.pRenderWindow->draw( rTuple.pBat2->GetShape());

        rTuple.pRenderWindow->draw( rTuple.pBall->ReferenceShape() );
    }
    else
    {
        bool boola=false;
    }
}