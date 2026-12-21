#pragma once
#include <SFML/Graphics.hpp>
#include <headers/alias.h>

enum class eBatMoveDirection : uint8
{
    NONE,
    UP,
    DOWN,
};

enum class ePlayerNumber : uint8
{
    PLAYER1,
    PLAYER2
};


class Bat
{

public:

    Bat(sf::Vector2f, ePlayerNumber);

    void UpdateHitVFX(const int iSimFrame, bool bHitSweetSpot);
    sf::Vector2f GetPosition() const { return m_vPosition ;}
    void SetPosition(sf::Vector2f _position) { m_vPosition = _position ; }

    sf::RectangleShape& GetRectReference(){ return m_hRectShape ;} 
    sf::RectangleShape GetShape() const { return m_hRectShape; }
    void SetShape( sf::RectangleShape _shape ) { m_hRectShape = _shape ;}

    float GetVelocity() const { return m_fVelocity ;}
    void SetVelocity(float _velocity ) { m_fVelocity = _velocity ;}

    float GetAccel() const {return m_fYaccel ;}
    float GetTopSpeed() const {return m_fYtopSpeed ;}

    float GetDecayRate() const {return m_fYdecayRate ;}

    ePlayerNumber GetPlayerNumber() const { return m_ePlayerNumber ;}

    void ModifyVelocity( float _speedMod ){ m_fVelocity += _speedMod ;}

    void UpdateTargetYPosition (float _fTargetYpos){ m_vPosition.y += _fTargetYpos;}

    void UpdateShapeToDesiredTransform(){m_hRectShape.setPosition(m_vPosition) ;}
    void UpdateDesiredToShapeTransform(){m_vPosition = m_hRectShape.getPosition() ;}

    bool IsWithinGameBounds(sf::Vector2u vRenderScreenArea)const{ return (m_vPosition.y < vRenderScreenArea.y + 20 && m_vPosition.y > 0.0f - 20) ;}
    bool IsHittingBottom(const sf::View pView) const {return m_vPosition.y + (5.0f + m_hRectShape.getSize().y/2 ) >= pView.getSize().y ;}
    bool IsHittingTop() const {return m_vPosition.y - (5.0f+ m_hRectShape.getSize().y/2 ) <= 0.0f ;}

    bool IsBouncing();


    eBatMoveDirection DetermCurrentMoveDirection(const sf::View* pView );

    eBatMoveDirection GetDesiredMoveDirection() const { return m_eDesiredMoveDirection; }
    void SetDesiredMoveDirection( eBatMoveDirection _direction ){ m_eDesiredMoveDirection = _direction ;}

    eBatMoveDirection GetCurrentMoveDirection() const { return m_eCurrentMoveDirection; }
    void SetCurrentMoveDirection( eBatMoveDirection _direction ){ m_eCurrentMoveDirection = _direction ;}

    uint8 GetBatVFXArrayLength()const{ return m_iHitFXArrayLength; }
    sf::RectangleShape* GetBatVFXShapeArray(){ return m_FXShape ;}

    void SetLastHitFrame (int hitFrame ){ m_iLastFrameBallWasHit = hitFrame; }
    int64 GetLastHitFrame()const{return m_iLastFrameBallWasHit ;}

    void IsUsingAnalogControls(bool bIsAnalog){ m_bIsDrivenByAnalog = bIsAnalog ;}

    void SetAnalogSpeedModifier(int iSpeedMod){m_iAnalogSpeedModifier = iSpeedMod ;}
    int GetAnalogSpeedModifier() const {return m_iAnalogSpeedModifier;}

    bool GetIsAIControlled() const { return m_bIsAIControlled ;}
    void SetIsAIControlled( bool bIsControlled ) { m_bIsAIControlled = bIsControlled ;}


private:

    sf::Vector2f m_vPosition;
    sf::RectangleShape m_hRectShape;

    static const uint8 m_iHitFXArrayLength = 8;
    int m_iLastFrameBallWasHit = -1;
    sf::RectangleShape m_FXShape[m_iHitFXArrayLength+1];
    ePlayerNumber m_ePlayerNumber;

    eBatMoveDirection m_eDesiredMoveDirection = eBatMoveDirection::NONE;
    eBatMoveDirection m_eCurrentMoveDirection = eBatMoveDirection::NONE;

    bool m_bIsDrivenByAnalog = true;
    bool m_bIsAIControlled = false;

    float m_fYaccel = m_bIsDrivenByAnalog ? 10050.0f : 3800.0f;
    const float m_fYtopSpeed = 50.00f;
    float m_fYdecayRate = m_bIsDrivenByAnalog ? 0.960f : 0.97f;

    float m_fVelocity = 0.0f;
    float m_fSpeed = 0.0f;
    int m_iAnalogSpeedModifier = 100;

};