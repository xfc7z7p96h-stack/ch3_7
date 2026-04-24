#include "SpartaPawn.h"


// Sets default values
ASpartaPawn::ASpartaPawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	CapsuleComp = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CapsuleComp"));
	RootComponent = CapsuleComp;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	MeshComp->SetupAttachment(RootComponent);

	SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArmComp->SetupAttachment(RootComponent);
	SpringArmComp->TargetArmLength = 500.f;
	SpringArmComp->bUsePawnControlRotation = true;

	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	CameraComp->SetupAttachment(SpringArmComp);

	FloatingPawnMovement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("FloatingMovement"));
	FloatingPawnMovement->UpdatedComponent = CapsuleComp;

	//시작 하면 조종을 플레이어 0이 맡음
	AutoPossessPlayer = EAutoReceiveInput::Player0;

	bUseControllerRotationYaw = true;


}

// Called when the game starts or when spawned
void ASpartaPawn::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* PC = Cast<APlayerController>(GetController());
	if (PC)
	{
		ULocalPlayer* LP = PC->GetLocalPlayer();
		if (LP)
		{
			UEnhancedInputLocalPlayerSubsystem* Subsystem =
				LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();

			if (Subsystem && IMC_Default)
			{
				Subsystem->AddMappingContext(IMC_Default, 0);
			}
		}
	}
	
}

// Called every frame
void ASpartaPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	FVector Start = GetActorLocation();
	FVector End = Start + FVector(0.f, 0.f, -120.f);

	FHitResult Hit;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	bool bHit = GetWorld()->LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		ECC_Visibility,
		Params
	);

	if (bHit && Velocity <= 0.f)
	{
		Velocity = 0.f;

		// 바닥 위로 위치 보정
		FVector Location = GetActorLocation();
		Location.Z = Hit.ImpactPoint.Z + 90.f;
		SetActorLocation(Location);
	}
	else
	{
		Velocity += Gravity * DeltaTime;

		FVector MoveDelta(0.f, 0.f, Velocity * DeltaTime);
		AddActorWorldOffset(MoveDelta, true);
	}
}

// Called to bind functionality to input
void ASpartaPawn::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (EnhancedInputComponent)
	{
		if (IA_Move)
		{
			EnhancedInputComponent->BindAction(IA_Move, ETriggerEvent::Triggered, this, &ASpartaPawn::Move);
		}

		if (IA_Look)
		{
			EnhancedInputComponent->BindAction(IA_Look, ETriggerEvent::Triggered, this, &ASpartaPawn::Look);
		}

		if (IA_UpDown)
		{
			EnhancedInputComponent->BindAction(IA_UpDown, ETriggerEvent::Triggered, this, &ASpartaPawn::UpDown);
		}

		if (IA_GravityOnOff)
		{
			EnhancedInputComponent->BindAction(IA_GravityOnOff, ETriggerEvent::Started, this, &ASpartaPawn::StopGravity);
		}
	}
}

void ASpartaPawn::Move(const FInputActionValue& Value)
{
	FVector2D MoveValue = Value.Get<FVector2D>();


	AddMovementInput(GetActorForwardVector(), MoveValue.Y);
	AddMovementInput(GetActorRightVector(), MoveValue.X);
}

void ASpartaPawn::Look(const FInputActionValue& Value)
{
	FVector2D LookValue = Value.Get<FVector2D>();

	AddControllerYawInput(LookValue.X);
	AddControllerPitchInput(LookValue.Y);

}

void ASpartaPawn::UpDown(const FInputActionValue& Value)
{
	float Axis = Value.Get<float>();

	AddActorWorldOffset(FVector(0, 0, Axis * speed * GetWorld()->GetDeltaSeconds()));
}

void ASpartaPawn::StopGravity(const FInputActionValue& value)
{
	bool bNewTickState = !IsActorTickEnabled();
	SetActorTickEnabled(!IsActorTickEnabled());
	UE_LOG(LogTemp, Warning, TEXT("Gravity Tick: %s"),
		bNewTickState ? TEXT("ON") : TEXT("OFF"));
}

