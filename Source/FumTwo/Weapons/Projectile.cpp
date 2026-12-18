// Fill out your copyright notice in the Description page of Project Settings.


#include "Projectile.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/SphereComponent.h"
#include "Damageable.h"

AProjectile::AProjectile()
{
	PrimaryActorTick.bCanEverTick = true;

	constexpr double DefaultRadiusCm = 2.5;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("Collision Sphere"));
	CollisionSphere->InitSphereRadius(DefaultRadiusCm);
	CollisionSphere->BodyInstance.SetCollisionProfileName(TEXT("Projectile"));
	CollisionSphere->SetGenerateOverlapEvents(true);
	CollisionSphere->SetNotifyRigidBodyCollision(true);
	CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &AProjectile::OnOverlapBegin);
	CollisionSphere->OnComponentHit.AddDynamic(this, &AProjectile::OnHit);
	RootComponent = CollisionSphere;

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Projectile Movement"));
	ProjectileMovement->UpdatedComponent = CollisionSphere;
	ProjectileMovement->InitialSpeed = 10000.f;
	ProjectileMovement->ProjectileGravityScale = 0.f;
	ProjectileMovement->MaxSpeed = 0.f;
	ProjectileMovement->bRotationFollowsVelocity = true;
	ProjectileMovement->bSweepCollision = true;
	
	InitialLifeSpan = 3.f;
}

void AProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (ProjectileMovement)
		AddTickPrerequisiteComponent(ProjectileMovement);
}

void AProjectile::SetCollisionRadius(const double RadiusCm)
{
	if (!CollisionSphere || RadiusCm <= 0.0)
		return;

	CollisionSphere->SetSphereRadius(RadiusCm, true);
}

void AProjectile::SetDamageDA(const UDamageDA* NewDamageDA)
{
	DamageDA = NewDamageDA;
}

void AProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AProjectile::OnOverlapBegin(UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& OverlapResult)
{
	if (DamageActor(OtherActor, OverlapResult.BoneName))
		Destroy();
}

bool AProjectile::DamageActor(AActor* OtherActor, const FName& BoneName) const
{
	IDamageable* DamageableActor = Cast<IDamageable>(OtherActor);
	if (!DamageableActor || !DamageDA)
		return false;

	DamageableActor->TakeDamage(*DamageDA, BoneName);
	return true;
}

void AProjectile::OnHit(
	UPrimitiveComponent* HitComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	FVector NormalImpulse,
	const FHitResult& Hit)
{
	if (OtherActor && OtherActor != this && OtherComp)
	{
		UE_LOG(LogTemp, Display, TEXT("HIT SOMETHING"));
		Destroy();
	}
}

void AProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}
