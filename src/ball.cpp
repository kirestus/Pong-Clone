#include <headers/ball.h>
#include <assert.h>

static constexpr float g_BALLSIZE = 20.0f;
static constexpr float g_SpeedUpBoostOnBasicHit = 600.0f; // Make These Globals In a config file
static constexpr float g_SpeedUpBoostOnSweetSpotHit = 750.0f; // Make These Globals In a config file

Ball::Ball(std::shared_ptr<sf::View> pView)
{
    
    m_vBallTranslationPosition = sf::Vector3f( pView->getSize().x/2, pView->getSize().y/2, 0 );
    m_sShape.setSize(sf::Vector2f(g_BALLSIZE,g_BALLSIZE));
    m_sShape.setFillColor(sf::Color::White);
    m_sShape.setOrigin(sf::Vector2f(m_sShape.getSize().x/2,m_sShape.getSize().y/2));
    m_sShape.setPosition(m_vBallTranslationPosition.x ,m_vBallTranslationPosition.y);
}

//----------------------------------------------------------

void Ball::ReboundFromBat(const float fCollisionDelta, const float fBatVelocity)
{

    const bool bIsHittingSweetSpot = abs(fCollisionDelta) < 30.0f; 
    SetLastHitOnSweetSpot(bIsHittingSweetSpot);

    constexpr float fStankMultiplier = 4.0f ;

    if (bIsHittingSweetSpot)
    {
        SetYSpeed( GetYSpeed() - (fCollisionDelta) *10.0f + fBatVelocity* 0.8f * fStankMultiplier );
    }
    else{
        SetYSpeed( GetYSpeed() - (fCollisionDelta) *10.0f + fBatVelocity* 0.4f);
    }

    if (abs(m_v2CurrentBallSpeed.x) < m_fTopSpeed )
    {

        float fSpeedUpBoost = IsLastHitOnSweetSpot() ? g_SpeedUpBoostOnSweetSpotHit : g_SpeedUpBoostOnBasicHit  ;
        m_v2CurrentBallSpeed.x = m_v2CurrentBallSpeed.x > 0.0f ? m_v2CurrentBallSpeed.x += fSpeedUpBoost : m_v2CurrentBallSpeed.x -= fSpeedUpBoost;
    }
    SetXSpeed( GetXSpeed()*-1.0 );
}

//----------------------------------------------------------

void Ball::ServeBall(bool bIsPlayer1)
{
    m_v2CurrentBallSpeed.x = bIsPlayer1 ? abs(m_v2InitialSpeed.x)*-1.0f : abs(m_v2InitialSpeed.x);
    SetLastHitOnSweetSpot(false);

    return;
}

//----------------------------------------------------------

void Ball::DetermineBallState()
{
    const eBallState eCurrentBallState = GetCurrentBallState();
    const eBallState eDesiredBallState = GetDesiredBallState();
    eBallState eNewBallState = eCurrentBallState;

    if (eDesiredBallState == eBallState::None )
    {
        if (GetXSpeed() < 0)
        {
            eNewBallState = eBallState::RIGHT;
        }
        else if(GetXSpeed() > 0)
        {
            eNewBallState = eBallState::LEFT;
        }
    }

    if (eCurrentBallState == eBallState::ResetGamePosition )
    {
        m_sShape.setPosition(m_vBallTranslationPosition.x ,m_vBallTranslationPosition.y);
        //game reset state will go to either left or right
        if (eDesiredBallState == eBallState::AtPlayer1)
        {
            eNewBallState = eBallState::AtPlayer1;
        }
        else if (eDesiredBallState == eBallState::AtPlayer2)
        {
            eNewBallState = eBallState::AtPlayer2;
        }
        else
        {
            eNewBallState = eBallState::LEFT;
        }
    }
    else if (eCurrentBallState == eBallState::GoalOnPlayer1 )
    {
        eNewBallState = eBallState::AtPlayer1;
    }
        else if (eCurrentBallState == eBallState::GoalOnPlayer2 )
    {
        eNewBallState = eBallState::AtPlayer2;
    }
    else if (eCurrentBallState == eBallState::AtPlayer1 )
    {
        if( eDesiredBallState == eBallState::RIGHT) 
        {
            ServeBall(true);
            eNewBallState = eDesiredBallState;
        }
    }
    else if (eCurrentBallState == eBallState::AtPlayer2)
    {
        if (eDesiredBallState == eBallState::LEFT)
        {
            ServeBall(false);
            eNewBallState = eDesiredBallState;
        }
    }
    else // assuming its moving left or right or colliding
    {
        
        if ( eDesiredBallState == eBallState::HitBallLeft || eDesiredBallState == eBallState::HitBallRight )
        {
            //inverse the desired move state
            if (eDesiredBallState == eBallState::HitBallLeft)
            {
                eNewBallState = eBallState::RIGHT;
            }
            else if (eDesiredBallState == eBallState::HitBallRight)
            {
                eNewBallState = eBallState::LEFT;
            }
            SetDesiredBallState(eBallState::None);
        }
        else if( eDesiredBallState == eBallState::GoalOnPlayer1)
        {
            eNewBallState = eBallState::AtPlayer2;
        }
        else if ( eDesiredBallState == eBallState::GoalOnPlayer2 )
        {
            eNewBallState = eBallState::AtPlayer1;
        }
            else if(eDesiredBallState == eBallState::HitBottomWall || eDesiredBallState == eBallState::HitTopWall )
        {
            //todo move this out of here
            if (m_v2CurrentBallSpeed.y <= m_fTopSpeed)
            {
                SetYSpeed(GetYSpeed()*-1.1f);
            }
            else
            {
                SetYSpeed(GetYSpeed()*-1.0f);
            }
            SetDesiredBallState(eBallState::None);
            eNewBallState = eDesiredBallState;
        }
    }

    assert(eNewBallState != eBallState::None && "StateMachine is NONE Update When Called to after scoring a goal");
    SetCurrentBallState(eNewBallState);
}

//----------------------------------------------------------

void Ball::UpdateBallPosition(const float fDeltaT,  const bool isPaused)
{
    if (isPaused)
    { 
        return; 
    }
    m_vBallTranslationPosition.x -= GetXSpeed()*fDeltaT;
    m_vBallTranslationPosition.y -= GetYSpeed()*fDeltaT;
    m_sShape.setPosition(GetTranslationPosition().x, GetTranslationPosition().y);
}

//----------------------------------------------------------

void Ball::OnBatCollision(const float fCollisionDelta, const float fBatVelocity)
{

    if(GetCurrentBallState() == eBallState::LEFT)
    {
        SetDesiredBallState(eBallState::HitBallRight);
        SetLastCollisiontype( eCollisionType::CollisionWithPlayer1);
    }
    else
    {
        SetDesiredBallState(eBallState::HitBallLeft);
        SetLastCollisiontype( eCollisionType::CollisionWithPlayer2);
    }

    ReboundFromBat(fCollisionDelta, fBatVelocity);
}

//----------------------------------------------------------

void Ball::OnWallCollision(const float fScreenHeight)
{

    if( m_vBallTranslationPosition.y < fScreenHeight/2.0f)
    {
        SetDesiredBallState(eBallState::HitTopWall);
        SetLastCollisiontype( eCollisionType::CollisionWithTopWall);
    }
    else
    {
        SetDesiredBallState(eBallState::HitBottomWall);
        SetLastCollisiontype( eCollisionType::CollisionWithBottomWall);
    }
}

//----------------------------------------------------------

void Ball::OnScoreGoal(const bool isLeft)
{
        if (isLeft)
        {
            SetDesiredBallState(eBallState::GoalOnPlayer1);
        }
        else
        {
            SetDesiredBallState(eBallState::GoalOnPlayer2);
        }

        SetLastCollisiontype( eCollisionType::CollisionWithGoalZone);
}

//----------------------------------------------------------

void Ball::UpdateBallTrail(const int64 iSimFrame)
{
    constexpr uint8 iFramesBetweenVFXDraw = 3;
    if (iSimFrame % iFramesBetweenVFXDraw == 0)
    {
        for (int8 i = GetTrailShapeArrayLength(); i >= 0; i --)
        {
            m_sShapeTrail[0] = m_sShape;
            m_sShapeTrail[i] = m_sShapeTrail[i-1];
            const float fScaleModifier = GetTrailShapeArrayLength() - 0.08f;
            
            const bool bIsGoingRight = GetCurrentBallState() == eBallState::RIGHT;

            sf::Color TrailColor = sf::Color(150,150,150,200/i*2);
            if(IsLastHitOnSweetSpot())
            {
                TrailColor = bIsGoingRight ? sf::Color(255,100,100,230/i*2) : sf::Color(100,100,255,240/i*2);
            }
            m_sShapeTrail[i].setFillColor(TrailColor);
            m_sShapeTrail[i].setScale(sf::Vector2f(fScaleModifier/GetTrailShapeArrayLength(),fScaleModifier/GetTrailShapeArrayLength()));

        }
    }
}

//----------------------------------------------------------
