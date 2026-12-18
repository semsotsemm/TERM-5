using UnityEngine;

public class TankShoot : MonoBehaviour
{
    public GameObject corePrefab;
    public float barrelLength = 9.0f;
    public float reloadTime = 3.0f;

    private bool isPlayerGun;
    private float reloadTimer = 0f;
    private Texture2D ringTexture;
    private Color32[] ringPixels;

    private const int RingTexSize = 64;
    private const float RingScreenSize = 44f;

    void Start()
    {
        isPlayerGun = transform.root.GetComponent<bot_script>() == null;
    }

    void Update()
    {
        if (!isPlayerGun)
        {
            return;
        }

        if (reloadTimer > 0f)
        {
            reloadTimer = Mathf.Max(0f, reloadTimer - Time.deltaTime);
        }

        if (Input.GetKeyDown(KeyCode.Space) && reloadTimer <= 0f)
        {
            Fire();
            reloadTimer = reloadTime;
        }
    }

    void OnGUI()
    {
        if (!isPlayerGun || reloadTimer <= 0f)
        {
            return;
        }

        if (ringTexture == null)
        {
            ringTexture = new Texture2D(RingTexSize, RingTexSize, TextureFormat.RGBA32, false)
            {
                filterMode = FilterMode.Bilinear,
                wrapMode = TextureWrapMode.Clamp
            };
            ringPixels = new Color32[RingTexSize * RingTexSize];
        }

        float progress = Mathf.Clamp01(1f - (reloadTimer / reloadTime));
        UpdateRingTexture(progress);

        Rect rect = new Rect(
            (Screen.width - RingScreenSize) * 0.5f,
            (Screen.height - RingScreenSize) * 0.5f,
            RingScreenSize,
            RingScreenSize
        );
        GUI.DrawTexture(rect, ringTexture);
    }

    void UpdateRingTexture(float progress)
    {
        const float center = (RingTexSize - 1) * 0.5f;
        const float outerRadius = 26.5f;
        const float innerRadius = 23.0f;
        const float feather = 1.0f;
        const float twoPi = Mathf.PI * 2f;

        for (int py = 0; py < RingTexSize; py++)
        {
            float dy = py - center;
            int rowOffset = py * RingTexSize;

            for (int px = 0; px < RingTexSize; px++)
            {
                float dx = px - center;
                float dist = Mathf.Sqrt(dx * dx + dy * dy);

                float outerEdge = Mathf.Clamp01((outerRadius - dist) / feather);
                float innerEdge = Mathf.Clamp01((dist - innerRadius) / feather);
                float ringMask = outerEdge * innerEdge;

                if (ringMask <= 0f)
                {
                    ringPixels[rowOffset + px] = new Color32(0, 0, 0, 0);
                    continue;
                }

                float angle = Mathf.Atan2(dx, dy);
                if (angle < 0f)
                {
                    angle += twoPi;
                }
                float normAngle = angle / twoPi;

                float fillAlpha = normAngle <= progress ? 0.95f : 0.20f;
                byte a = (byte)Mathf.RoundToInt(ringMask * fillAlpha * 255f);
                ringPixels[rowOffset + px] = new Color32(255, 255, 255, a);
            }
        }

        ringTexture.SetPixels32(ringPixels);
        ringTexture.Apply(false);
    }

    void OnDestroy()
    {
        if (ringTexture != null)
        {
            Destroy(ringTexture);
        }
    }

    public void Fire(bool firedByBot = false)
    {
        Transform owner = transform.root;
        Vector3 spawnPosition = transform.position + transform.forward * barrelLength;
        if (CoreMove.FindHit(transform.position, transform.forward, barrelLength, owner, out _))
        {
            spawnPosition = transform.position;
        }
        Quaternion spawnRotation = transform.rotation * Quaternion.Euler(90f, 0f, 0f);

        GameObject projectile = Instantiate(corePrefab, spawnPosition, spawnRotation);
        CoreMove coreMove = projectile.GetComponent<CoreMove>();
        Collider projCol = projectile.GetComponent<Collider>();
        BoxCollider ownerCol = owner.GetComponent<BoxCollider>();

        if (firedByBot)
        {
            coreMove.botOwner = owner;
        }
        else
        {
            coreMove.shooterOwner = owner;
        }

        if (projCol != null && ownerCol != null)
        {
            Physics.IgnoreCollision(projCol, ownerCol);
        }

        AudioSource shot = GetComponent<AudioSource>();
        if (shot != null && shot.clip != null)
        {
            shot.PlayOneShot(shot.clip);
        }
    }
}
